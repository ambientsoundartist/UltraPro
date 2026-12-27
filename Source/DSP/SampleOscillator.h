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
// Supports embedded RIFF WAV 'smpl' chunk loop points (Forward, Ping-Pong, Reverse).
// Outputs silence when no sample is loaded in the slot.
class SampleOscillator {
public:
    void prepare(double hostSampleRate) noexcept {
        sr = std::max(8000.0, hostSampleRate);
    }

    void setSample(const std::vector<float>* data,
                   double sourceSampleRate = 44100.0,
                   double rootMidiNote = 60.0,
                   const SampleLoopInfo& loop = {}) noexcept {
        userSample = data;
        fileSr = std::max(8000.0, sourceSampleRate);
        sampleRootNote = rootMidiNote;
        loopInfo = loop;
        validateLoop();
    }

    void setLoopInfo(const SampleLoopInfo& loop) noexcept {
        loopInfo = loop;
        validateLoop();
    }

    void clearSample() noexcept {
        userSample = nullptr;
        loopInfo = {};
        phase = 0.0;
        dir = 1.0;
        finished = false;
    }

    bool hasSample() const noexcept {
        return userSample != nullptr && !userSample->empty();
    }

    void noteOn(float midiNote, const SamplePlayParams& p = {}, float extraDetuneCents = 0.0f) noexcept {
        finished = false;
        latchedReverse = p.reverse;
        latchedLoop = p.loopEnabled;
        dir = latchedReverse ? -1.0 : 1.0;

        const double len = hasSample() ? static_cast<double>(userSample->size()) : 1.0;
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

    float processSample(float pitchOffsetSemitones = 0.0f) noexcept {
        if (!hasSample() || finished) return 0.0f;

        const double nD = static_cast<double>(userSample->size());
        const size_t n = userSample->size();
        const double pClamped = std::clamp(phase, 0.0, std::max(0.0, nD - 1.0));
        const size_t i0 = std::min(static_cast<size_t>(pClamped), n - 1);
        const bool useLoop = latchedLoop && loopInfo.hasLoop;
        size_t i1 = i0 + 1;
        if (useLoop && i0 + 1 >= loopInfo.loopEnd) {
            i1 = (loopInfo.loopType == 1) ? i0 : loopInfo.loopStart;
        } else if (i1 >= n) {
            i1 = latchedLoop ? 0 : (n - 1);
        }
        const float frac = static_cast<float>(pClamped - std::floor(pClamped));
        const float out = (*userSample)[i0] * (1.0f - frac) + (*userSample)[i1] * frac;

        const double step = sampleStep * std::pow(2.0, pitchOffsetSemitones / 12.0);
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
                    phase = ls + std::fmod(phase - ls, lLen);
                } else if (dir < 0.0 && phase < ls) {
                    // Only trap inside loop once playback has entered or passed below loopEnd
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
        return out;
    }

private:
    void validateLoop() noexcept {
        if (!hasSample() || !loopInfo.hasLoop) {
            loopInfo.hasLoop = false;
            return;
        }
        const size_t n = userSample->size();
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
    double sampleRootNote = 60.0;
    bool latchedReverse = false;
    bool latchedLoop = true;
    bool finished = false;
    SampleLoopInfo loopInfo{};
    const std::vector<float>* userSample = nullptr;
};

} // namespace up94
