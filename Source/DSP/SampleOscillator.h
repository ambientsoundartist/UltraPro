#pragma once

#include <cmath>
#include <vector>
#include <algorithm>

namespace up94 {

struct SamplePlayParams {
    float startOffset01 = 0.0f;    // Note-On latched: 0.0 .. 0.99
    bool loopEnabled = true;       // true = loop continuously, false = one-shot
    bool reverse = false;          // true = play backward from end -> start
    float transposeSemitones = 0.0f; // -24 .. +24 st
    float pan = 0.0f;              // -1.0 (L) .. 0.0 (C) .. +1.0 (R)
};

// Pure user-loaded WAV sample playback oscillator (no built-in synth waveforms).
// Outputs silence when no sample is loaded in the slot.
class SampleOscillator {
public:
    void prepare(double hostSampleRate) noexcept {
        sr = std::max(8000.0, hostSampleRate);
    }

    void setSample(const std::vector<float>* data,
                   double sourceSampleRate = 44100.0,
                   double rootMidiNote = 60.0) noexcept {
        userSample = data;
        fileSr = std::max(8000.0, sourceSampleRate);
        sampleRootNote = rootMidiNote;
    }

    void clearSample() noexcept {
        userSample = nullptr;
        phase = 0.0;
        finished = false;
    }

    bool hasSample() const noexcept {
        return userSample != nullptr && !userSample->empty();
    }

    void noteOn(float midiNote, const SamplePlayParams& p = {}) noexcept {
        finished = false;
        latchedReverse = p.reverse;
        latchedLoop = p.loopEnabled;

        const double len = hasSample() ? static_cast<double>(userSample->size()) : 1.0;
        const double startFrac = std::clamp(static_cast<double>(p.startOffset01), 0.0, 0.99);
        if (latchedReverse) {
            phase = (len - 1.0) * (1.0 - startFrac);
        } else {
            phase = (len - 1.0) * startFrac;
        }

        const double srRatio = fileSr / sr;
        sampleStep = srRatio * std::pow(2.0, (midiNote + p.transposeSemitones - sampleRootNote) / 12.0);
    }

    float processSample(float pitchOffsetSemitones = 0.0f) noexcept {
        if (!hasSample() || finished) return 0.0f;

        const double nD = static_cast<double>(userSample->size());
        const size_t n = userSample->size();
        const double pClamped = std::clamp(phase, 0.0, std::max(0.0, nD - 1.0));
        const size_t i0 = static_cast<size_t>(pClamped) % n;
        const size_t i1 = (i0 + 1) % n;
        const float frac = static_cast<float>(pClamped - std::floor(pClamped));
        const float out = (*userSample)[i0] * (1.0f - frac) + (*userSample)[i1] * frac;

        const double step = sampleStep * std::pow(2.0, pitchOffsetSemitones / 12.0);
        if (latchedReverse) {
            phase -= step;
            if (phase < 0.0) {
                if (latchedLoop) phase += nD;
                else { phase = 0.0; finished = true; }
            }
        } else {
            phase += step;
            if (phase >= nD) {
                if (latchedLoop) phase -= nD;
                else { phase = nD - 1.0; finished = true; }
            }
        }
        return out;
    }

private:
    double sr = 44100.0;
    double fileSr = 44100.0;
    double phase = 0.0;
    double sampleStep = 1.0;
    double sampleRootNote = 60.0;
    bool latchedReverse = false;
    bool latchedLoop = true;
    bool finished = false;
    const std::vector<float>* userSample = nullptr;
};

} // namespace up94
