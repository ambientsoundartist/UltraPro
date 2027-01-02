#pragma once

#include <cmath>
#include <algorithm>
#include <cstdint>

namespace up94 {

// Clean-room 5-waveform LFO modeled after the 1994 E-mu UltraProteus (FI434 Rev. A):
// 0 = Rand, 1 = Tri, 2 = Sine, 3 = Saw, 4 = Square
// Rate: 0.052..25 Hz, Delay: 0..13 s, Variation: 0..127, Amount: -128..+127
struct LFOParams {
    int shape = 2;          // Default Sine (matches pre-v0.7.0 behavior)
    float rateHz = 1.6f;    // 0.052..25 Hz
    float delaySec = 0.0f;  // 0..13 s
    float variation = 0.0f; // 0..127
    float amount = 127.0f;  // -128..+127 (default +127 keeps v0.6.1 presets identical)
};

class LFO {
public:
    static constexpr int kNumShapes = 5;

    static const char* shapeName(int idx) noexcept {
        static const char* kNames[] = { "Rand (S&H)", "Triangle", "Sine", "Sawtooth", "Square" };
        return (idx >= 0 && idx < kNumShapes) ? kNames[idx] : "Sine";
    }

    void prepare(double sampleRate) noexcept {
        sr = std::max(8000.0, sampleRate);
        invSr = 1.0 / sr;
        reset();
    }

    void reset() noexcept {
        phase = 0.0;
        delayElapsed = 0.0;
        rampEnv = 1.0f;
        randVal = 0.0f;
        rateMult = 1.0f;
        ampMult = 1.0f;
        lastOut = 0.0f;
    }

    void noteOn(const LFOParams& p, uint32_t seed) noexcept {
        rng = seed ? seed : 0x9e3779b9u;
        phase = 0.0;
        delayElapsed = 0.0;
        rampEnv = (p.delaySec > 0.005f) ? 0.0f : 1.0f;
        randVal = nextRandBipolar();

        // Variation (0..127): introduces subtle per-note rate & depth differences
        const float var01 = std::clamp(p.variation / 127.0f, 0.0f, 1.0f);
        rateMult = 1.0f + nextRandBipolar() * var01 * 0.35f;
        ampMult  = std::clamp(1.0f + nextRandBipolar() * var01 * 0.25f, 0.5f, 1.25f);
    }

    float processSample(const LFOParams& p, float rateModHz = 0.0f, double stepSamples = 1.0) noexcept {
        const float delayS = std::clamp(p.delaySec, 0.0f, 13.0f);
        const double dt = stepSamples * invSr;
        if (delayS > 0.005f && delayElapsed < static_cast<double>(delayS)) {
            delayElapsed += dt;
            rampEnv = 0.0f;
        } else if (rampEnv < 1.0f) {
            // Smooth ~40ms fade-in after delay completes to avoid zipper jumps
            rampEnv = std::min(1.0f, rampEnv + static_cast<float>(dt * 25.0));
        }

        const float baseRate = std::clamp(p.rateHz * rateMult + rateModHz, 0.052f, 25.0f);
        phase += static_cast<double>(baseRate) * dt;
        if (phase >= 1.0) {
            phase -= std::floor(phase);
            randVal = nextRandBipolar();
        }

        float raw = 0.0f;
        const float ph = static_cast<float>(phase);
        switch (std::clamp(p.shape, 0, kNumShapes - 1)) {
            case 0: // Random (Sample & Hold)
                raw = randVal;
                break;
            case 1: // Triangle
                raw = (ph < 0.25f) ? (4.0f * ph)
                    : (ph < 0.75f) ? (2.0f - 4.0f * ph)
                                   : (4.0f * ph - 4.0f);
                break;
            case 2: // Sine
                raw = std::sin(6.2831853071795864769f * ph);
                break;
            case 3: // Sawtooth
                raw = 2.0f * ph - 1.0f;
                break;
            case 4: // Square
                raw = (ph < 0.5f) ? 1.0f : -1.0f;
                break;
            default:
                raw = std::sin(6.2831853071795864769f * ph);
                break;
        }

        const float amtNorm = std::clamp(p.amount / 127.0f, -1.0f, 1.0f);
        lastOut = raw * rampEnv * ampMult * amtNorm;
        return lastOut;
    }

    float getLastOutput() const noexcept { return lastOut; }

private:
    float nextRandBipolar() noexcept {
        rng = rng * 1664525u + 1013904223u;
        return static_cast<float>(static_cast<int32_t>(rng >> 8) & 0x00ffffff) / 8388608.0f - 1.0f;
    }

    double sr = 44100.0;
    double invSr = 1.0 / 44100.0;
    double phase = 0.0;
    double delayElapsed = 0.0;
    float rampEnv = 1.0f;
    float randVal = 0.0f;
    float rateMult = 1.0f;
    float ampMult = 1.0f;
    float lastOut = 0.0f;
    uint32_t rng = 0x12345678u;
};

} // namespace up94
