#pragma once

#include <cmath>
#include <algorithm>
#include <cstdint>

namespace up94 {

// Simple, warm 2-pole LP Tone Filter (UltraProteus Note-On Tone pre-filter).
// toneNorm: 0.0 (dark ~220 Hz) .. 1.0 (open ~18 kHz).
class ToneLPFilter {
public:
    void prepare(double sampleRate) noexcept {
        sr = std::max(8000.0, sampleRate);
        reset();
        setCutoffNorm(1.0f);
    }

    void reset() noexcept {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    void setCutoffNorm(float toneNorm) noexcept {
        const float t = std::clamp(toneNorm, 0.0f, 1.0f);
        if (t >= 0.999f) {
            bypassed = true;
            return;
        }
        bypassed = false;
        // Log-space mapping: 220 Hz .. 18000 Hz
        const float nyq = static_cast<float>(0.45 * sr);
        const float fc = std::min(nyq, 220.0f * std::pow(18000.0f / 220.0f, t));
        const float w0 = 6.2831853071795864769f * fc / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float sinW = std::sin(w0);
        const float alpha = sinW / (2.0f * 0.70710678f); // Butterworth Q
        const float a0Inv = 1.0f / (1.0f + alpha);
        b0 = ((1.0f - cosW) * 0.5f) * a0Inv;
        b1 = (1.0f - cosW) * a0Inv;
        b2 = b0;
        a1 = (-2.0f * cosW) * a0Inv;
        a2 = (1.0f - alpha) * a0Inv;
    }

    float processSample(float x) noexcept {
        if (bypassed) return x;
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    double sr = 44100.0;
    bool bypassed = true;
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

// Hardware-scaled AHDSR / DAHDSR envelope (FI434 Rev. A):
// - Alt Volume AHDSR: Attack/Hold/Decay/Sustain/Release in 0..99 (delay = 0)
// - Aux DAHDSR:       Delay in 0..127, A/H/D/S/R in 0..99, Amount in -1..+1
struct EnvelopeParams {
    float delay = 0.0f;    // 0..127 (used by Aux DAHDSR)
    float attack = 2.0f;   // 0..99
    float hold = 0.0f;     // 0..99
    float decay = 35.0f;   // 0..99
    float sustain = 80.0f; // 0..99
    float release = 28.0f; // 0..99
    float amount = 1.0f;   // -1.0..+1.0 (Aux DAHDSR signed depth)
};

class DAHDSREnvelope {
public:
    enum class Stage : uint8_t { Idle = 0, Delay, Attack, Hold, Decay, Sustain, Release };

    void prepare(double sampleRate) noexcept {
        sr = std::max(8000.0, sampleRate);
        invSr = 1.0f / static_cast<float>(sr);
        reset();
    }

    void reset() noexcept {
        stage = Stage::Idle;
        value = 0.0f;
        stageTimerSec = 0.0f;
        releaseStartVal = 0.0f;
    }

    void noteOn(const EnvelopeParams& p) noexcept {
        params = p;
        lastAtkMod = 0.0f; lastDecMod = 0.0f; lastRelMod = 0.0f;
        sustainLevel = std::clamp(p.sustain / 99.0f, 0.0f, 1.0f);
        delaySec   = delayToSeconds(p.delay);
        attackSec  = paramToSeconds(p.attack, 0.001f, 8.0f);
        holdSec    = paramToSeconds(p.hold, 0.0f, 6.0f);
        decaySec   = paramToSeconds(p.decay, 0.002f, 12.0f);
        releaseSec = paramToSeconds(p.release, 0.002f, 12.0f);
        stageTimerSec = 0.0f;

        if (delaySec > 0.0001f) {
            stage = Stage::Delay;
            value = 0.0f;
        } else {
            stage = Stage::Attack;
            value = 0.0f;
        }
    }

    // Realtime A/D/R time modulation (+ increases time, - decreases time per manual p. 123)
    void setRealtimeTimeMods(float atkMod99, float decMod99, float relMod99) noexcept {
        if (std::abs(atkMod99 - lastAtkMod) > 0.01f) {
            lastAtkMod = atkMod99;
            attackSec = paramToSeconds(std::clamp(params.attack + atkMod99, 0.0f, 99.0f), 0.001f, 8.0f);
        }
        if (std::abs(decMod99 - lastDecMod) > 0.01f) {
            lastDecMod = decMod99;
            decaySec = paramToSeconds(std::clamp(params.decay + decMod99, 0.0f, 99.0f), 0.002f, 12.0f);
        }
        if (std::abs(relMod99 - lastRelMod) > 0.01f) {
            lastRelMod = relMod99;
            releaseSec = paramToSeconds(std::clamp(params.release + relMod99, 0.0f, 99.0f), 0.002f, 12.0f);
        }
    }

    void noteOff() noexcept {
        if (stage == Stage::Idle || stage == Stage::Release) return;
        releaseStartVal = value;
        stageTimerSec = 0.0f;
        stage = Stage::Release;
    }

    bool isActive() const noexcept { return stage != Stage::Idle; }
    float getRawValue() const noexcept { return value; }
    int getStageIndex() const noexcept { return static_cast<int>(stage); }
    float getStageProgress() const noexcept {
        switch (stage) {
            case Stage::Delay:   return delaySec   > 1e-4f ? std::clamp(stageTimerSec / delaySec,   0.0f, 1.0f) : 1.0f;
            case Stage::Attack:  return attackSec  > 1e-4f ? std::clamp(stageTimerSec / attackSec,  0.0f, 1.0f) : 1.0f;
            case Stage::Hold:    return holdSec    > 1e-4f ? std::clamp(stageTimerSec / holdSec,    0.0f, 1.0f) : 1.0f;
            case Stage::Decay:   return decaySec   > 1e-4f ? std::clamp(stageTimerSec / decaySec,   0.0f, 1.0f) : 1.0f;
            case Stage::Sustain: return 0.5f;
            case Stage::Release: return releaseSec > 1e-4f ? std::clamp(stageTimerSec / releaseSec, 0.0f, 1.0f) : 1.0f;
            default:             return 0.0f;
        }
    }

    float processSample() noexcept {
        const float dt = invSr;

        switch (stage) {
            case Stage::Idle:
                value = 0.0f;
                return 0.0f;

            case Stage::Delay:
                stageTimerSec += dt;
                value = 0.0f;
                if (stageTimerSec >= delaySec) {
                    stageTimerSec = 0.0f;
                    stage = Stage::Attack;
                }
                break;

            case Stage::Attack:
                stageTimerSec += dt;
                if (attackSec <= 0.0005f || stageTimerSec >= attackSec) {
                    value = 1.0f;
                    stageTimerSec = 0.0f;
                    stage = (holdSec > 0.0001f) ? Stage::Hold : Stage::Decay;
                } else {
                    value = stageTimerSec / attackSec;
                }
                break;

            case Stage::Hold:
                stageTimerSec += dt;
                value = 1.0f;
                if (stageTimerSec >= holdSec) {
                    stageTimerSec = 0.0f;
                    stage = Stage::Decay;
                }
                break;

            case Stage::Decay: {
                stageTimerSec += dt;
                if (decaySec <= 0.0005f || stageTimerSec >= decaySec) {
                    value = sustainLevel;
                    stage = Stage::Sustain;
                } else {
                    const float inv = 1.0f - (stageTimerSec / decaySec);
                    const float curve = (inv * inv) * (0.78f + 0.22f * inv);
                    value = sustainLevel + (1.0f - sustainLevel) * curve;
                }
                break;
            }

            case Stage::Sustain:
                value = sustainLevel;
                break;

            case Stage::Release: {
                stageTimerSec += dt;
                if (releaseSec <= 0.0005f || stageTimerSec >= releaseSec) {
                    value = 0.0f;
                    stage = Stage::Idle;
                } else {
                    const float inv = 1.0f - (stageTimerSec / releaseSec);
                    const float curve = (inv * inv) * (0.78f + 0.22f * inv);
                    value = releaseStartVal * curve;
                }
                break;
            }
        }

        return value * params.amount;
    }

private:
    static float delayToSeconds(float d0_127) noexcept {
        const float n = std::clamp(d0_127 / 127.0f, 0.0f, 1.0f);
        return n * n * std::sqrt(n) * 10.0f; // 0 .. 10 s
    }

    static float paramToSeconds(float x0_99, float minSec, float maxSec) noexcept {
        const float n = std::clamp(x0_99 / 99.0f, 0.0f, 1.0f);
        if (n <= 0.0f) return minSec;
        return minSec + (maxSec - minSec) * (n * n * n);
    }

    double sr = 44100.0;
    float invSr = 1.0f / 44100.0f;
    float lastAtkMod = 0.0f, lastDecMod = 0.0f, lastRelMod = 0.0f;
    Stage stage = Stage::Idle;
    EnvelopeParams params{};
    float sustainLevel = 0.8f;
    float delaySec = 0.0f;
    float attackSec = 0.01f;
    float holdSec = 0.0f;
    float decaySec = 0.5f;
    float releaseSec = 0.3f;
    float stageTimerSec = 0.0f;
    float releaseStartVal = 0.0f;
    float value = 0.0f;
};

} // namespace up94
