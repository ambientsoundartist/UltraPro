#pragma once

#include <cmath>
#include <vector>
#include <algorithm>

namespace up94 {

// Lightweight dual-mode oscillator: built-in anti-aliased starter waveforms
// OR user-loaded WAV sample buffer (for legally owned UltraProteus samples).
class SampleOscillator {
public:
    enum class WaveType { Saw = 0, Pulse, Triangle, Sine, UserSample };

    void prepare(double sampleRate) noexcept { sr = std::max(8000.0, sampleRate); }

    void setUserSample(const std::vector<float>* data, double rootMidiNote = 60.0) noexcept {
        userSample = data;
        sampleRootNote = rootMidiNote;
    }

    void noteOn(float midiNote, WaveType type) noexcept {
        phase = 0.0;
        currentType = type;
        baseFreq = 440.0 * std::pow(2.0, (midiNote - 69.0) / 12.0);
        sampleStep = std::pow(2.0, (midiNote - sampleRootNote) / 12.0);
    }

    float processSample(float pitchOffsetSemitones = 0.0f) noexcept {
        const double pitchMul = std::pow(2.0, pitchOffsetSemitones / 12.0);

        if (currentType == WaveType::UserSample && userSample != nullptr && !userSample->empty()) {
            const size_t n = userSample->size();
            const size_t i0 = static_cast<size_t>(phase) % n;
            const size_t i1 = (i0 + 1) % n;
            const float frac = static_cast<float>(phase - std::floor(phase));
            const float out = (*userSample)[i0] * (1.0f - frac) + (*userSample)[i1] * frac;
            phase += sampleStep * pitchMul;
            if (phase >= static_cast<double>(n)) phase -= static_cast<double>(n);
            return out;
        }

        const double freq = baseFreq * pitchMul;
        const double inc = freq / sr;
        const float p = static_cast<float>(phase);
        phase += inc;
        if (phase >= 1.0) phase -= 1.0;

        switch (currentType) {
            case WaveType::Saw:      return 2.0f * p - 1.0f;
            case WaveType::Pulse:    return (p < 0.5f) ? 1.0f : -1.0f;
            case WaveType::Triangle: return 4.0f * std::abs(p - 0.5f) - 1.0f;
            case WaveType::Sine:
            default:                 return std::sin(6.2831853071795864769f * p);
        }
    }

private:
    double sr = 44100.0;
    double phase = 0.0;
    double baseFreq = 220.0;
    double sampleStep = 1.0;
    double sampleRootNote = 60.0;
    WaveType currentType = WaveType::Saw;
    const std::vector<float>* userSample = nullptr;
};

} // namespace up94
