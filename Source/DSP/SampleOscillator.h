#pragma once

#include <cmath>
#include <vector>
#include <algorithm>

namespace up94 {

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
    }

    bool hasSample() const noexcept {
        return userSample != nullptr && !userSample->empty();
    }

    void noteOn(float midiNote) noexcept {
        phase = 0.0;
        const double srRatio = fileSr / sr;
        sampleStep = srRatio * std::pow(2.0, (midiNote - sampleRootNote) / 12.0);
    }

    float processSample(float pitchOffsetSemitones = 0.0f) noexcept {
        if (!hasSample()) return 0.0f;

        const double pitchMul = std::pow(2.0, pitchOffsetSemitones / 12.0);
        const size_t n = userSample->size();
        const size_t i0 = static_cast<size_t>(phase) % n;
        const size_t i1 = (i0 + 1) % n;
        const float frac = static_cast<float>(phase - std::floor(phase));
        const float out = (*userSample)[i0] * (1.0f - frac) + (*userSample)[i1] * frac;

        phase += sampleStep * pitchMul;
        if (phase >= static_cast<double>(n)) phase -= static_cast<double>(n);
        return out;
    }

private:
    double sr = 44100.0;
    double fileSr = 44100.0;
    double phase = 0.0;
    double sampleStep = 1.0;
    double sampleRootNote = 60.0;
    const std::vector<float>* userSample = nullptr;
};

} // namespace up94
