#pragma once

#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace up94 {

// Clean-room stereo Dual Digital FX engine modeled after the 1994 E-mu UltraProteus
// FX A (Space/Mod/Delay/Echo/Reverb) & FX B (Fuzz/Mod/Delay/Ring Mod) with B->A routing
// (0..100% send, 101 = Only into FX A).
class DualEffects {
public:
    enum class FXAType : int {
        Off = 0,
        Chorus,
        Flange,
        Phaser,
        Delay,
        Echo,
        Room,
        Hall,
        Plate,
        Count
    };

    enum class FXBType : int {
        Off = 0,
        Fuzz,
        FuzzLite,
        Chorus,
        Flange,
        Phaser,
        Delay,
        RingMod,
        Count
    };

    static const char* fxAName(int idx) noexcept {
        static const char* kNames[] = {
            "Off", "Chorus", "Flange", "Phaser",
            "Delay (209ms)", "Echo (400ms)", "Room Reverb", "Hall Reverb", "Plate Reverb"
        };
        return (idx >= 0 && idx < static_cast<int>(FXAType::Count)) ? kNames[idx] : "Off";
    }

    static const char* fxBName(int idx) noexcept {
        static const char* kNames[] = {
            "Off", "Fuzz", "Fuzz Lite", "Chorus",
            "Flange", "Phaser", "Delay (104ms)", "Ring Mod"
        };
        return (idx >= 0 && idx < static_cast<int>(FXBType::Count)) ? kNames[idx] : "Off";
    }

    void prepare(double sampleRate) {
        sr = std::max(8000.0, sampleRate);
        const int maxDelay = static_cast<int>(sr * 0.45) + 16;
        dlyAL.assign(maxDelay, 0.0f);
        dlyAR.assign(maxDelay, 0.0f);
        dlyBL.assign(maxDelay, 0.0f);
        dlyBR.assign(maxDelay, 0.0f);
        dlyPosA = dlyPosB = 0;

        // Schroeder comb & allpass buffers scaled for current sample rate
        const float s = static_cast<float>(sr / 44100.0);
        const int combLens[4] = {
            std::max(16, static_cast<int>(1557 * s)),
            std::max(16, static_cast<int>(1617 * s)),
            std::max(16, static_cast<int>(1491 * s)),
            std::max(16, static_cast<int>(1422 * s))
        };
        const int apLens[2] = {
            std::max(8, static_cast<int>(225 * s)),
            std::max(8, static_cast<int>(556 * s))
        };
        for (int i = 0; i < 4; ++i) {
            combL[i].assign(combLens[i], 0.0f);
            combR[i].assign(combLens[i] + 23, 0.0f);
            combPosL[i] = combPosR[i] = 0;
        }
        for (int i = 0; i < 2; ++i) {
            apL[i].assign(apLens[i], 0.0f);
            apR[i].assign(apLens[i] + 17, 0.0f);
            apPosL[i] = apPosR[i] = 0;
        }
        reset();
    }

    void reset() noexcept {
        std::fill(dlyAL.begin(), dlyAL.end(), 0.0f);
        std::fill(dlyAR.begin(), dlyAR.end(), 0.0f);
        std::fill(dlyBL.begin(), dlyBL.end(), 0.0f);
        std::fill(dlyBR.begin(), dlyBR.end(), 0.0f);
        for (int i = 0; i < 4; ++i) {
            std::fill(combL[i].begin(), combL[i].end(), 0.0f);
            std::fill(combR[i].begin(), combR[i].end(), 0.0f);
            combPosL[i] = combPosR[i] = 0;
            apStateAL[i] = apStateAR[i] = apStateBL[i] = apStateBR[i] = 0.0f;
        }
        for (int i = 0; i < 2; ++i) {
            std::fill(apL[i].begin(), apL[i].end(), 0.0f);
            std::fill(apR[i].begin(), apR[i].end(), 0.0f);
            apPosL[i] = apPosR[i] = 0;
        }
        lfoA = lfoB = ringPhase = 0.0;
        dampL = dampR = 0.0f;
    }

    void processStereo(float& inOutL, float& inOutR,
                       int fxAType, float fxAMix, float fxAParam, float fxAFb,
                       int fxBType, float fxBMix, float fxBParam, float fxBFb,
                       int bToA) noexcept {
        const float dryL = inOutL;
        const float dryR = inOutR;

        // --- FX B ---
        float bWetL = 0.0f, bWetR = 0.0f;
        processFXB(dryL, dryR, bWetL, bWetR, static_cast<FXBType>(fxBType), fxBParam, fxBFb);
        const float mixB = std::clamp(fxBMix, 0.0f, 1.0f);
        const float bOutL = dryL * (1.0f - mixB) + bWetL * mixB;
        const float bOutR = dryR * (1.0f - mixB) + bWetR * mixB;

        // --- B -> A Routing (0..100% send, 101 = Only into FX A) ---
        const bool bOnlyIntoA = (bToA >= 101);
        const float sendFrac = bOnlyIntoA ? 1.0f : std::clamp(bToA / 100.0f, 0.0f, 1.0f);
        const float aInL = dryL * (1.0f - sendFrac) + bOutL * sendFrac;
        const float aInR = dryR * (1.0f - sendFrac) + bOutR * sendFrac;

        // --- FX A ---
        float aWetL = 0.0f, aWetR = 0.0f;
        processFXA(aInL, aInR, aWetL, aWetR, static_cast<FXAType>(fxAType), fxAParam, fxAFb);
        const float mixA = std::clamp(fxAMix, 0.0f, 1.0f);
        const float aOutL = aInL * (1.0f - mixA) + aWetL * mixA;
        const float aOutR = aInR * (1.0f - mixA) + aWetR * mixA;

        // Direct B bypass when B->A < 101
        if (bOnlyIntoA || static_cast<FXBType>(fxBType) == FXBType::Off) {
            inOutL = aOutL;
            inOutR = aOutR;
        } else {
            const float directB = 1.0f - sendFrac;
            inOutL = aOutL + bOutL * directB * mixB * 0.5f;
            inOutR = aOutR + bOutR * directB * mixB * 0.5f;
        }

        // Safety soft limiter
        inOutL = std::tanh(inOutL);
        inOutR = std::tanh(inOutR);
    }

private:
    static float readInterp(const std::vector<float>& buf, int writePos, float delaySamples) noexcept {
        const int sz = static_cast<int>(buf.size());
        if (sz < 2) return 0.0f;
        const float d = std::clamp(delaySamples, 1.0f, static_cast<float>(sz - 2));
        float rp = static_cast<float>(writePos) - d;
        while (rp < 0.0f) rp += static_cast<float>(sz);
        const int i0 = static_cast<int>(rp) % sz;
        const int i1 = (i0 + 1) % sz;
        const float frac = rp - std::floor(rp);
        return buf[i0] + (buf[i1] - buf[i0]) * frac;
    }

    static float allpass4Stage(float x, float coeff, std::array<float, 4>& st) noexcept {
        float y = x;
        for (int i = 0; i < 4; ++i) {
            const float out = -coeff * y + st[i];
            st[i] = y + coeff * out;
            y = out;
        }
        return y;
    }

    void processFXA(float inL, float inR, float& outL, float& outR,
                    FXAType type, float param, float fb) noexcept {
        const float p = std::clamp(param, 0.0f, 1.0f);
        const float f = std::clamp(fb, 0.0f, 0.92f);
        const int sz = static_cast<int>(dlyAL.size());
        if (sz < 4 || type == FXAType::Off) { outL = inL; outR = inR; return; }

        switch (type) {
            case FXAType::Chorus: {
                const float rate = 0.15f + p * 3.5f;
                lfoA += rate / sr; if (lfoA >= 1.0) lfoA -= 1.0;
                const float sL = std::sin(6.2831853f * static_cast<float>(lfoA));
                const float sR = std::cos(6.2831853f * static_cast<float>(lfoA));
                const float dL = (0.012f + (0.004f + f * 0.006f) * sL) * static_cast<float>(sr);
                const float dR = (0.014f + (0.004f + f * 0.006f) * sR) * static_cast<float>(sr);
                dlyAL[dlyPosA] = inL;
                dlyAR[dlyPosA] = inR;
                outL = readInterp(dlyAL, dlyPosA, dL);
                outR = readInterp(dlyAR, dlyPosA, dR);
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Flange: {
                const float rate = 0.08f + p * 2.2f;
                lfoA += rate / sr; if (lfoA >= 1.0) lfoA -= 1.0;
                const float sL = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoA));
                const float sR = 0.5f + 0.5f * std::cos(6.2831853f * static_cast<float>(lfoA));
                const float dL = (0.001f + sL * 0.006f) * static_cast<float>(sr);
                const float dR = (0.001f + sR * 0.006f) * static_cast<float>(sr);
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dR);
                dlyAL[dlyPosA] = std::tanh(inL + rL * f * 0.85f);
                dlyAR[dlyPosA] = std::tanh(inR + rR * f * 0.85f);
                outL = rL;
                outR = rR;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Phaser: {
                const float rate = 0.1f + p * 3.0f;
                lfoA += rate / sr; if (lfoA >= 1.0) lfoA -= 1.0;
                const float modL = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoA));
                const float modR = 0.5f + 0.5f * std::cos(6.2831853f * static_cast<float>(lfoA));
                outL = allpass4Stage(inL, 0.25f + modL * 0.55f * (0.4f + f * 0.6f), apStateAL);
                outR = allpass4Stage(inR, 0.25f + modR * 0.55f * (0.4f + f * 0.6f), apStateAR);
                break;
            }
            case FXAType::Delay:
            case FXAType::Echo: {
                const float maxMs = (type == FXAType::Delay) ? 209.0f : 400.0f;
                const float ms = 12.0f + p * (maxMs - 12.0f);
                const float dL = ms * 0.001f * static_cast<float>(sr);
                const float dR = dL * (type == FXAType::Echo ? 0.75f : 1.0f);
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dR);
                dlyAL[dlyPosA] = std::tanh(inL + rL * f);
                dlyAR[dlyPosA] = std::tanh(inR + rR * f);
                outL = rL;
                outR = rR;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Room:
            case FXAType::Hall:
            case FXAType::Plate: {
                const float baseFb = (type == FXAType::Room) ? 0.68f : (type == FXAType::Plate ? 0.80f : 0.84f);
                const float damp = (type == FXAType::Plate) ? 0.12f : (type == FXAType::Room ? 0.35f : 0.28f);
                const float gFb = std::clamp(baseFb * (0.5f + p * 0.55f) + f * 0.12f, 0.25f, 0.94f);
                const float mono = 0.5f * (inL + inR);
                float sumL = 0.0f, sumR = 0.0f;
                for (int i = 0; i < 4; ++i) {
                    const float yL = combL[i][combPosL[i]];
                    const float yR = combR[i][combPosR[i]];
                    dampL = yL * (1.0f - damp) + dampL * damp;
                    dampR = yR * (1.0f - damp) + dampR * damp;
                    combL[i][combPosL[i]] = mono + dampL * gFb;
                    combR[i][combPosR[i]] = mono + dampR * gFb;
                    combPosL[i] = (combPosL[i] + 1) % static_cast<int>(combL[i].size());
                    combPosR[i] = (combPosR[i] + 1) % static_cast<int>(combR[i].size());
                    sumL += yL;
                    sumR += yR;
                }
                sumL *= 0.25f;
                sumR *= 0.25f;
                for (int i = 0; i < 2; ++i) {
                    const float bL = apL[i][apPosL[i]];
                    const float oL = -0.5f * sumL + bL;
                    apL[i][apPosL[i]] = sumL + 0.5f * oL;
                    apPosL[i] = (apPosL[i] + 1) % static_cast<int>(apL[i].size());
                    sumL = oL;

                    const float bR = apR[i][apPosR[i]];
                    const float oR = -0.5f * sumR + bR;
                    apR[i][apPosR[i]] = sumR + 0.5f * oR;
                    apPosR[i] = (apPosR[i] + 1) % static_cast<int>(apR[i].size());
                    sumR = oR;
                }
                outL = sumL;
                outR = sumR;
                break;
            }
            default:
                outL = inL; outR = inR;
                break;
        }
    }

    void processFXB(float inL, float inR, float& outL, float& outR,
                    FXBType type, float param, float fb) noexcept {
        const float p = std::clamp(param, 0.0f, 1.0f);
        const float f = std::clamp(fb, 0.0f, 0.92f);
        const int sz = static_cast<int>(dlyBL.size());
        if (sz < 4 || type == FXBType::Off) { outL = inL; outR = inR; return; }

        switch (type) {
            case FXBType::Fuzz: {
                const float drive = 2.0f + p * 18.0f;
                outL = std::tanh(inL * drive) * (0.65f + f * 0.25f);
                outR = std::tanh(inR * drive) * (0.65f + f * 0.25f);
                break;
            }
            case FXBType::FuzzLite: {
                const float drive = 1.2f + p * 5.0f;
                outL = std::tanh(inL * drive);
                outR = std::tanh(inR * drive);
                break;
            }
            case FXBType::Chorus: {
                const float rate = 0.2f + p * 4.0f;
                lfoB += rate / sr; if (lfoB >= 1.0) lfoB -= 1.0;
                const float sL = std::sin(6.2831853f * static_cast<float>(lfoB));
                const float sR = std::cos(6.2831853f * static_cast<float>(lfoB));
                const float dL = (0.011f + (0.003f + f * 0.006f) * sL) * static_cast<float>(sr);
                const float dR = (0.013f + (0.003f + f * 0.006f) * sR) * static_cast<float>(sr);
                dlyBL[dlyPosB] = inL;
                dlyBR[dlyPosB] = inR;
                outL = readInterp(dlyBL, dlyPosB, dL);
                outR = readInterp(dlyBR, dlyPosB, dR);
                dlyPosB = (dlyPosB + 1) % sz;
                break;
            }
            case FXBType::Flange: {
                const float rate = 0.1f + p * 2.8f;
                lfoB += rate / sr; if (lfoB >= 1.0) lfoB -= 1.0;
                const float sL = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoB));
                const float sR = 0.5f + 0.5f * std::cos(6.2831853f * static_cast<float>(lfoB));
                const float dL = (0.001f + sL * 0.005f) * static_cast<float>(sr);
                const float dR = (0.001f + sR * 0.005f) * static_cast<float>(sr);
                const float rL = readInterp(dlyBL, dlyPosB, dL);
                const float rR = readInterp(dlyBR, dlyPosB, dR);
                dlyBL[dlyPosB] = std::tanh(inL + rL * f * 0.85f);
                dlyBR[dlyPosB] = std::tanh(inR + rR * f * 0.85f);
                outL = rL;
                outR = rR;
                dlyPosB = (dlyPosB + 1) % sz;
                break;
            }
            case FXBType::Phaser: {
                const float rate = 0.15f + p * 3.5f;
                lfoB += rate / sr; if (lfoB >= 1.0) lfoB -= 1.0;
                const float modL = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoB));
                const float modR = 0.5f + 0.5f * std::cos(6.2831853f * static_cast<float>(lfoB));
                outL = allpass4Stage(inL, 0.2f + modL * 0.6f * (0.4f + f * 0.6f), apStateBL);
                outR = allpass4Stage(inR, 0.2f + modR * 0.6f * (0.4f + f * 0.6f), apStateBR);
                break;
            }
            case FXBType::Delay: {
                const float ms = 8.0f + p * (104.0f - 8.0f);
                const float dL = ms * 0.001f * static_cast<float>(sr);
                const float rL = readInterp(dlyBL, dlyPosB, dL);
                const float rR = readInterp(dlyBR, dlyPosB, dL);
                dlyBL[dlyPosB] = std::tanh(inL + rL * f);
                dlyBR[dlyPosB] = std::tanh(inR + rR * f);
                outL = rL;
                outR = rR;
                dlyPosB = (dlyPosB + 1) % sz;
                break;
            }
            case FXBType::RingMod: {
                const float hz = 25.0f + p * p * 1200.0f;
                ringPhase += hz / sr; if (ringPhase >= 1.0) ringPhase -= 1.0;
                const float cL = std::sin(6.2831853f * static_cast<float>(ringPhase));
                const float cR = std::sin(6.2831853f * static_cast<float>(ringPhase + f * 0.25f));
                outL = inL * cL * 1.35f;
                outR = inR * cR * 1.35f;
                break;
            }
            default:
                outL = inL; outR = inR;
                break;
        }
    }

    double sr = 44100.0;
    double lfoA = 0.0, lfoB = 0.0, ringPhase = 0.0;

    std::vector<float> dlyAL, dlyAR, dlyBL, dlyBR;
    int dlyPosA = 0, dlyPosB = 0;

    std::array<std::vector<float>, 4> combL{}, combR{};
    std::array<int, 4> combPosL{}, combPosR{};
    std::array<std::vector<float>, 2> apL{}, apR{};
    std::array<int, 2> apPosL{}, apPosR{};
    float dampL = 0.0f, dampR = 0.0f;

    std::array<float, 4> apStateAL{}, apStateAR{}, apStateBL{}, apStateBR{};
};

} // namespace up94
