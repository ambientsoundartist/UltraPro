#pragma once

#include <cmath>
#include <vector>
#include <algorithm>
#include <cstddef>

namespace up94 {

struct SampleLoopInfo {
    bool hasLoop = false;
    size_t loopStart = 0;   // inclusive sample frame index
    size_t loopEnd = 0;     // exclusive sample frame index (smpl.end + 1)
    int loopType = 0;       // 0 = Forward, 1 = Ping-Pong (Alternating), 2 = Reverse
};

struct SamplePlayParams {
    float startOffset01 = 0.0f;    // Note-On latched: 0.0 .. 0.99
    bool loopEnabled = true;       // true = loop (respecting embedded smpl loop if present), false = one-shot
    bool reverse = false;          // true = play backward from end -> start
    float transposeSemitones = 0.0f; // -24 .. +24 st
    float pan = 0.0f;              // -1.0 (L) .. 0.0 (C) .. +1.0 (R)
    // v0.9.5 UltraProteus menu additions
    bool nonTranspose = false;     // true = keyboard does not control pitch (drones/chiffs)
    float coarseTuneSt = 0.0f;     // -36 .. +36 semitones
    float fineTune64 = 0.0f;       // -64 .. +64 (1/64 semitone steps, +/-1 st, ~1.56 cents/step)
    int doubleDetune = 0;          // 0 = Off, 1..15 = Double + Detune thickening amount
};

// Pure user-loaded WAV sample playback oscillator (no built-in synth waveforms).
// v0.9.11: True stereo playback (L/R channels with mono fallback) and 4-point
// cubic Hermite (Catmull-Rom) interpolation with bit-exact unity bypass when on
// integer sample frames, preserving full high-frequency air and stereo image.
// Supports embedded RIFF WAV 'smpl' chunk loop points (Forward, Ping-Pong, Reverse).
class SampleOscillator {
public:
    void prepare(double hostSampleRate) noexcept {
        sr = std::max(8000.0, hostSampleRate);
    }

    void setSample(const std::vector<float>* dataL,
                   double sourceSampleRate = 44100.0,
                   double rootMidiNote = 60.0,
                   const SampleLoopInfo& loop = {},
                   const std::vector<float>* dataR = nullptr) noexcept {
        userSampleL = dataL;
        userSampleR = (dataR != nullptr && dataL != nullptr && dataR->size() == dataL->size())
                      ? dataR : nullptr;
        fileSr = std::max(8000.0, sourceSampleRate);
        sampleRootNote = rootMidiNote;
        loopInfo = loop;
        lastPitchOffset = 0.0f;
        cachedPitchMult = 1.0;
        validateLoop();
    }

    void setLoopInfo(const SampleLoopInfo& loop) noexcept {
        loopInfo = loop;
        validateLoop();
    }

    void clearSample() noexcept {
        userSampleL = nullptr;
        userSampleR = nullptr;
        loopInfo = {};
        phase = 0.0;
        dir = 1.0;
        finished = false;
    }

    bool hasSample() const noexcept {
        return userSampleL != nullptr && !userSampleL->empty();
    }

    bool isStereo() const noexcept {
        return userSampleR != nullptr && userSampleL != nullptr && userSampleR->size() == userSampleL->size();
    }

    void noteOn(float midiNote, const SamplePlayParams& p = {}, float extraDetuneCents = 0.0f) noexcept {
        finished = false;
        latchedReverse = p.reverse;
        latchedLoop = p.loopEnabled;
        dir = latchedReverse ? -1.0 : 1.0;

        const double len = hasSample() ? static_cast<double>(userSampleL->size()) : 1.0;
        const double startFrac = std::clamp(static_cast<double>(p.startOffset01), 0.0, 0.99);
        if (latchedReverse) {
            phase = (len - 1.0) * (1.0 - startFrac);
        } else {
            phase = (len - 1.0) * startFrac;
        }

        // If user starts inside a Reverse-type embedded loop without manual reverse toggle
        if (latchedLoop && loopInfo.hasLoop && loopInfo.loopType == 2 && !latchedReverse) {
            dir = -1.0;
            phase = static_cast<double>(loopInfo.loopEnd - 1);
        }

        const double srRatio = fileSr / sr;
        const double effectiveNote = p.nonTranspose ? sampleRootNote : static_cast<double>(midiNote);
        const double totalSemitones = (effectiveNote - sampleRootNote)
            + static_cast<double>(p.transposeSemitones)
            + static_cast<double>(p.coarseTuneSt)
            + static_cast<double>(p.fineTune64) / 64.0
            + static_cast<double>(extraDetuneCents) / 100.0;
        sampleStep = srRatio * std::pow(2.0, totalSemitones / 12.0);
    }

    // True stereo sample output using 4-point cubic Hermite interpolation
    void processSampleStereo(float& outL, float& outR, float pitchOffsetSemitones = 0.0f) noexcept {
        if (!hasSample() || finished) {
            outL = 0.0f;
            outR = 0.0f;
            return;
        }

        const size_t n = userSampleL->size();
        const double nD = static_cast<double>(n);
        const double pClamped = std::clamp(phase, 0.0, std::max(0.0, nD - 1.0));
        const double pFloor = std::floor(pClamped);
        const size_t i0 = std::min(static_cast<size_t>(pFloor), n - 1);
        const float frac = static_cast<float>(pClamped - pFloor);
        const bool useLoop = latchedLoop && loopInfo.hasLoop;

        if (frac < 1.0e-6f || n < 4) {
            outL = (*userSampleL)[i0];
            outR = isStereo() ? (*userSampleR)[i0] : outL;
        } else {
            const bool inLoop = useLoop && (i0 >= loopInfo.loopStart && i0 < loopInfo.loopEnd);
            const size_t im1 = neighborIndex(static_cast<ptrdiff_t>(i0) - 1, n, useLoop, inLoop);
            const size_t i1  = neighborIndex(static_cast<ptrdiff_t>(i0) + 1, n, useLoop, inLoop);
            const size_t i2  = neighborIndex(static_cast<ptrdiff_t>(i0) + 2, n, useLoop, inLoop);

            outL = cubicHermite((*userSampleL)[im1], (*userSampleL)[i0],
                                (*userSampleL)[i1],  (*userSampleL)[i2], frac);
            outR = isStereo()
                ? cubicHermite((*userSampleR)[im1], (*userSampleR)[i0],
                               (*userSampleR)[i1],  (*userSampleR)[i2], frac)
                : outL;
        }

        double step = sampleStep;
        if (std::abs(pitchOffsetSemitones) > 1.0e-5f) {
            if (std::abs(pitchOffsetSemitones - lastPitchOffset) > 1.0e-5f) {
                lastPitchOffset = pitchOffsetSemitones;
                cachedPitchMult = std::pow(2.0, static_cast<double>(pitchOffsetSemitones) / 12.0);
            }
            step = sampleStep * cachedPitchMult;
        }
        phase += step * dir;

        if (useLoop) {
            const double ls = static_cast<double>(loopInfo.loopStart);
            const double le = static_cast<double>(loopInfo.loopEnd);
            const double lLen = std::max(1.0, le - ls);

            if (loopInfo.loopType == 1) {
                // Ping-Pong (Alternating) loop between [ls, le)
                if (dir > 0.0 && phase >= le) {
                    phase = le - 1.0 - std::fmod(phase - le, lLen);
                    if (phase < ls) phase = ls;
                    dir = -1.0;
                } else if (dir < 0.0 && phase < ls) {
                    phase = ls + std::fmod(ls - phase, lLen);
                    if (phase >= le) phase = le - 1.0;
                    dir = 1.0;
                }
            } else {
                // Forward (type 0) or Reverse (type 2) seamless wrap inside [ls, le)
                if (dir > 0.0 && phase >= le) {
                    while (phase >= le) phase -= lLen;
                } else if (dir < 0.0 && phase < ls) {
                    if (phase + step < le) {
                        phase = le - 1.0 - std::fmod(ls - phase, lLen);
                        if (phase < ls) phase = ls;
                    }
                    if (phase < 0.0) {
                        phase = le - 1.0;
                    }
                }
            }
        } else {
            if (dir < 0.0) {
                if (phase < 0.0) {
                    if (latchedLoop) phase += nD;
                    else { phase = 0.0; finished = true; }
                }
            } else {
                if (phase >= nD) {
                    if (latchedLoop) phase -= nD;
                    else { phase = nD - 1.0; finished = true; }
                }
            }
        }
    }

    // Backwards-compatible mono sum helper
    float processSample(float pitchOffsetSemitones = 0.0f) noexcept {
        float L = 0.0f, R = 0.0f;
        processSampleStereo(L, R, pitchOffsetSemitones);
        return 0.5f * (L + R);
    }

private:
    static inline float cubicHermite(float ym1, float y0, float y1, float y2, float t) noexcept {
        // 4-point, 3rd-order Hermite (Catmull-Rom) interpolation:
        // flat passband well past 18 kHz with minimal aliasing compared to linear.
        const float c0 = y0;
        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    inline size_t neighborIndex(ptrdiff_t idx, size_t n, bool useLoop, bool inLoop) const noexcept {
        if (useLoop && inLoop) {
            const ptrdiff_t ls = static_cast<ptrdiff_t>(loopInfo.loopStart);
            const ptrdiff_t le = static_cast<ptrdiff_t>(loopInfo.loopEnd);
            const ptrdiff_t lLen = std::max<ptrdiff_t>(1, le - ls);
            if (loopInfo.loopType == 1) {
                // Ping-Pong: clamp at loop edges
                if (idx < ls) return static_cast<size_t>(ls);
                if (idx >= le) return static_cast<size_t>(le - 1);
                return static_cast<size_t>(idx);
            }
            if (idx >= le) {
                return static_cast<size_t>(ls + ((idx - ls) % lLen));
            }
            if (idx < ls) {
                // Wrap cleanly to the loop tail only while playhead is inside the loop
                return static_cast<size_t>(ls + (((idx - ls) % lLen) + lLen) % lLen);
            }
            return static_cast<size_t>(std::clamp<ptrdiff_t>(idx, 0, static_cast<ptrdiff_t>(n) - 1));
        }

        if (latchedLoop) {
            const ptrdiff_t nS = static_cast<ptrdiff_t>(n);
            ptrdiff_t m = idx % nS;
            if (m < 0) m += nS;
            return static_cast<size_t>(m);
        }
        return static_cast<size_t>(std::clamp<ptrdiff_t>(idx, 0, static_cast<ptrdiff_t>(n) - 1));
    }

    void validateLoop() noexcept {
        if (!hasSample() || !loopInfo.hasLoop) {
            loopInfo.hasLoop = false;
            return;
        }
        const size_t n = userSampleL->size();
        if (loopInfo.loopEnd > n) loopInfo.loopEnd = n;
        if (loopInfo.loopStart >= loopInfo.loopEnd || (loopInfo.loopEnd - loopInfo.loopStart) < 2) {
            loopInfo.hasLoop = false;
        }
    }

    double sr = 44100.0;
    double fileSr = 44100.0;
    double phase = 0.0;
    double dir = 1.0;
    double sampleStep = 1.0;
    double cachedPitchMult = 1.0;
    float lastPitchOffset = 0.0f;
    double sampleRootNote = 60.0;
    bool latchedReverse = false;
    bool latchedLoop = true;
    bool finished = false;
    SampleLoopInfo loopInfo{};
    const std::vector<float>* userSampleL = nullptr;
    const std::vector<float>* userSampleR = nullptr;
};

} // namespace up94
