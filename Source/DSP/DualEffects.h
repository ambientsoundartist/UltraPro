#pragma once

#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace up94 {

// Clean-room stereo Dual Digital FX engine modeled after the 1994 E-mu UltraProteus
// Operation Manual (FI434 Rev. A, Chapter 5, pp. 42-56):
// - FX A (23 effects + Off): Rooms, Halls, Chambers, Plates, Early Reflections 1-4,
//   Reverse Early Refl, Rain, Shimmer, Chorus (13-52ms), Flange (0.026-13ms),
//   Phaser, Delay (209ms), Cross Delay (209ms), Echo (400ms w/ feedback LPF).
// - FX B (8 effects + Off): Fuzz (in/out LPF), Fuzz Lite (soft-clip), Chorus,
//   Flange, Phaser, Delay (104ms), Cross Delay (104ms), Ring Mod (L x R or carrier).
// - B -> A routing: 0..100% send, 101 = Only into FX A.
// Note: Original v0.6-v0.9.9 enum indices are preserved verbatim at the top so
// existing .up94 presets load identically.
class DualEffects {
public:
    enum class FXAType : int {
        Off = 0,
        Chorus,           // Stereo Chorus (13-52 ms, inverted R LFO)
        Flange,           // Stereo Flange (0.026-6.5 ms base, up to 13 ms)
        Phaser,           // Stereo 4-stage Allpass Phaser
        Delay,            // Stereo Delay (0-209 ms)
        Echo,             // Stereo Echo (0-400 ms w/ feedback LPF)
        Room,             // Room Reverb (bright, medium)
        Hall,             // Hall 1 Reverb (large warm auditorium)
        Plate,            // Plate 1 Reverb (tight, bright, rapid buildup)
        // v0.9.10 appended manual FX A programs (zero index shift for .up94 presets)
        WarmRoom,         // Warm Room (more HF damping, slightly larger)
        SmallRoom1,       // Small Room 1 (shorter, higher density)
        SmallRoom2,       // Small Room 2 (damped small room)
        Hall2,            // Hall 2 (brighter, slap echo bloom)
        Hall3,            // Hall 3 (stadium, warmer, ~100ms pre-delay)
        Chamber1,         // Chamber 1 (bright hard walls, strong ER)
        Chamber2,         // Chamber 2 (warmer chamber)
        Plate2,           // Plate 2 (warmer, less dense than Plate 1)
        EarlyRefl1,       // Early Reflection 1 (small studio)
        EarlyRefl2,       // Early Reflection 2 (medium room)
        EarlyRefl3,       // Early Reflection 3 (large room)
        EarlyRefl4,       // Early Reflection 4 (sound stage)
        ReverseER,        // Reverse Early Reflection (exp-increasing taps)
        Rain,             // Rain (spatial filtered repeating taps)
        Shimmer,          // Shimmer (diffused taps + subtle flanging)
        CrossDelay,       // Cross Delay (0-209 ms ping-pong)
        Count
    };

    enum class FXBType : int {
        Off = 0,
        Fuzz,             // Stereo Fuzz (In LPF -> Fuzz -> Out LPF -> Vol)
        FuzzLite,         // Stereo Fuzz Lite (soft-clipping)
        Chorus,           // Stereo Chorus (13-52 ms)
        Flange,           // Stereo Flange (0.026-6.5 ms base, up to 13 ms)
        Phaser,           // Stereo 4-stage Allpass Phaser
        Delay,            // Stereo Delay (0-104 ms)
        RingMod,          // Ring Modulator (true L x R + optional sine carrier)
        // v0.9.10 appended manual FX B program
        CrossDelay,       // Cross Delay B (0-104 ms ping-pong)
        Count
    };

    static const char* fxAName(int idx) noexcept {
        static const char* kNames[] = {
            "Off",
            "Chorus",
            "Flange",
            "Phaser",
            "Delay (209ms)",
            "Echo (400ms)",
            "Room",
            "Hall 1",
            "Plate 1",
            "Warm Room",
            "Small Room 1",
            "Small Room 2",
            "Hall 2",
            "Hall 3 (100ms Pre)",
            "Chamber 1",
            "Chamber 2",
            "Plate 2",
            "Early Refl 1",
            "Early Refl 2",
            "Early Refl 3",
            "Early Refl 4",
            "Reverse Early Refl",
            "Rain",
            "Shimmer",
            "Cross Delay (209ms)"
        };
        return (idx >= 0 && idx < static_cast<int>(FXAType::Count)) ? kNames[idx] : "Off";
    }

    static const char* fxBName(int idx) noexcept {
        static const char* kNames[] = {
            "Off",
            "Fuzz",
            "Fuzz Lite",
            "Chorus",
            "Flange",
            "Phaser",
            "Delay (104ms)",
            "Ring Mod",
            "Cross Delay (104ms)"
        };
        return (idx >= 0 && idx < static_cast<int>(FXBType::Count)) ? kNames[idx] : "Off";
    }

    void prepare(double sampleRate) {
        sr = std::max(8000.0, sampleRate);
        const int maxDelay = static_cast<int>(sr * 0.45) + 32;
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
        echoLpL = echoLpR = 0.0f;
        fuzzInLpL = fuzzInLpR = fuzzOutLpL = fuzzOutLpR = 0.0f;
    }

    void processStereo(float& inOutL, float& inOutR,
                       int fxAType, float fxAMix, float fxAParam, float fxAFb,
                       int fxBType, float fxBMix, float fxBParam, float fxBFb,
                       int bToA) noexcept {
        const bool fxAActive = (static_cast<FXAType>(fxAType) != FXAType::Off && fxAMix > 0.0001f);
        const bool fxBActive = (static_cast<FXBType>(fxBType) != FXBType::Off && fxBMix > 0.0001f);
        if (!fxAActive && !fxBActive) {
            if (std::abs(inOutL) > 1.0f) inOutL = std::tanh(inOutL);
            if (std::abs(inOutR) > 1.0f) inOutR = std::tanh(inOutR);
            return;
        }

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

        // Safety soft limiter only when exceeding 0 dBFS
        if (std::abs(inOutL) > 1.0f) inOutL = std::tanh(inOutL);
        if (std::abs(inOutR) > 1.0f) inOutR = std::tanh(inOutR);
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

    void processReverb(float inL, float inR, float& outL, float& outR,
                       float baseFb, float damp, float preDelayMs, float apCoeff,
                       float p, float f) noexcept {
        const int sz = static_cast<int>(dlyAL.size());
        float srcL = inL, srcR = inR;
        if (preDelayMs > 0.5f && sz > 16) {
            const float pdSamp = preDelayMs * 0.001f * static_cast<float>(sr);
            dlyAL[dlyPosA] = inL;
            dlyAR[dlyPosA] = inR;
            srcL = readInterp(dlyAL, dlyPosA, pdSamp);
            srcR = readInterp(dlyAR, dlyPosA, pdSamp);
            dlyPosA = (dlyPosA + 1) % sz;
        }

        const float gFb = std::clamp(baseFb * (0.48f + p * 0.58f) + f * 0.10f, 0.20f, 0.96f);
        const float mono = 0.5f * (srcL + srcR);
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
            const float oL = -apCoeff * sumL + bL;
            apL[i][apPosL[i]] = sumL + apCoeff * oL;
            apPosL[i] = (apPosL[i] + 1) % static_cast<int>(apL[i].size());
            sumL = oL;

            const float bR = apR[i][apPosR[i]];
            const float oR = -apCoeff * sumR + bR;
            apR[i][apPosR[i]] = sumR + apCoeff * oR;
            apPosR[i] = (apPosR[i] + 1) % static_cast<int>(apR[i].size());
            sumR = oR;
        }
        outL = sumL;
        outR = sumR;
    }

    void processEarlyRefl(float inL, float inR, float& outL, float& outR,
                          float scale, bool reverseTaps, float ambience, float f) noexcept {
        const int sz = static_cast<int>(dlyAL.size());
        if (sz < 16) { outL = inL; outR = inR; return; }
        dlyAL[dlyPosA] = inL;
        dlyAR[dlyPosA] = inR;

        // 6 lightweight stereo taps scaled from small studio (ER1) to sound stage (ER4)
        static const float kFwdTapsL[6] = { 0.008f, 0.017f, 0.029f, 0.043f, 0.061f, 0.083f };
        static const float kFwdTapsR[6] = { 0.011f, 0.021f, 0.034f, 0.049f, 0.067f, 0.091f };
        static const float kFwdGains[6] = { 0.85f,  0.70f,  0.56f,  0.44f,  0.34f,  0.24f  };
        static const float kRevGains[6] = { 0.16f,  0.25f,  0.38f,  0.54f,  0.72f,  0.90f  };

        float accL = 0.0f, accR = 0.0f;
        const float srF = static_cast<float>(sr);
        for (int i = 0; i < 6; ++i) {
            const float gain = reverseTaps ? kRevGains[i] : kFwdGains[i];
            accL += readInterp(dlyAL, dlyPosA, kFwdTapsL[i] * scale * srF) * gain;
            accR += readInterp(dlyAR, dlyPosA, kFwdTapsR[i] * scale * srF) * gain;
        }
        accL *= 0.36f;
        accR *= 0.36f;

        // Ambience parameter adds diffusion via existing 4-stage allpass
        const float diff = std::clamp(ambience * 0.7f + f * 0.25f, 0.0f, 0.82f);
        if (diff > 0.02f) {
            const float dL = allpass4Stage(accL, 0.35f + diff * 0.35f, apStateAL);
            const float dR = allpass4Stage(accR, 0.35f + diff * 0.35f, apStateAR);
            outL = accL * (1.0f - diff) + dL * diff;
            outR = accR * (1.0f - diff) + dR * diff;
        } else {
            outL = accL;
            outR = accR;
        }
        dlyPosA = (dlyPosA + 1) % sz;
    }

    void processFXA(float inL, float inR, float& outL, float& outR,
                    FXAType type, float param, float fb) noexcept {
        const float p = std::clamp(param, 0.0f, 1.0f);
        const float f = std::clamp(fb, 0.0f, 0.94f);
        const int sz = static_cast<int>(dlyAL.size());
        if (sz < 4 || type == FXAType::Off) { outL = inL; outR = inR; return; }

        switch (type) {
            case FXAType::Chorus: {
                // Manual p. 49: 13-52 ms delay range, inverted R LFO phase
                const float rate = 0.12f + p * 3.2f;
                lfoA += rate / sr; if (lfoA >= 1.0) lfoA -= 1.0;
                const float sL = std::sin(6.2831853f * static_cast<float>(lfoA));
                const float sR = -sL;
                const float dL = (0.024f + (0.006f + f * 0.012f) * sL) * static_cast<float>(sr);
                const float dR = (0.027f + (0.006f + f * 0.012f) * sR) * static_cast<float>(sr);
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dR);
                dlyAL[dlyPosA] = inL + rL * f * 0.35f;
                dlyAR[dlyPosA] = inR + rR * f * 0.35f;
                outL = rL;
                outR = rR;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Flange: {
                // Manual p. 47: 0.026-6.5 ms base, modulated up to 13 ms
                const float rate = 0.08f + p * 2.2f;
                lfoA += rate / sr; if (lfoA >= 1.0) lfoA -= 1.0;
                const float sL = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoA));
                const float sR = 0.5f + 0.5f * std::cos(6.2831853f * static_cast<float>(lfoA));
                const float dL = (0.0002f + sL * 0.0125f) * static_cast<float>(sr);
                const float dR = (0.0002f + sR * 0.0125f) * static_cast<float>(sr);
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
            case FXAType::Delay: {
                const float ms = 8.0f + p * (209.0f - 8.0f);
                const float dL = ms * 0.001f * static_cast<float>(sr);
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dL);
                dlyAL[dlyPosA] = std::tanh(inL + rL * f);
                dlyAR[dlyPosA] = std::tanh(inR + rR * f);
                outL = rL;
                outR = rR;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::CrossDelay: {
                // Manual p. 51: 0-209 ms ping-pong (output & feedback cross L <-> R)
                const float ms = 8.0f + p * (209.0f - 8.0f);
                const float dL = ms * 0.001f * static_cast<float>(sr);
                const float dR = dL * 0.78f;
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dR);
                dlyAL[dlyPosA] = std::tanh(inL + rR * f);
                dlyAR[dlyPosA] = std::tanh(inR + rL * f);
                outL = rR;
                outR = rL;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Echo: {
                // Manual p. 52: 0-400 ms with low-pass filter inside feedback path (analog tape echo)
                const float ms = 12.0f + p * (400.0f - 12.0f);
                const float dL = ms * 0.001f * static_cast<float>(sr);
                const float dR = dL * 0.75f;
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dR);
                echoLpL = echoLpL * 0.52f + rL * 0.48f;
                echoLpR = echoLpR * 0.52f + rR * 0.48f;
                dlyAL[dlyPosA] = std::tanh(inL + echoLpL * f);
                dlyAR[dlyPosA] = std::tanh(inR + echoLpR * f);
                outL = rL;
                outR = rR;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Room:       processReverb(inL, inR, outL, outR, 0.68f, 0.34f,  0.0f, 0.48f, p, f); break;
            case FXAType::WarmRoom:   processReverb(inL, inR, outL, outR, 0.72f, 0.52f,  8.0f, 0.48f, p, f); break;
            case FXAType::SmallRoom1: processReverb(inL, inR, outL, outR, 0.56f, 0.28f,  0.0f, 0.58f, p, f); break;
            case FXAType::SmallRoom2: processReverb(inL, inR, outL, outR, 0.58f, 0.50f,  4.0f, 0.56f, p, f); break;
            case FXAType::Hall:       processReverb(inL, inR, outL, outR, 0.84f, 0.30f, 18.0f, 0.52f, p, f); break;
            case FXAType::Hall2:      processReverb(inL, inR, outL, outR, 0.86f, 0.16f, 28.0f, 0.55f, p, f); break;
            case FXAType::Hall3:      processReverb(inL, inR, outL, outR, 0.89f, 0.44f,100.0f, 0.54f, p, f); break;
            case FXAType::Chamber1:   processReverb(inL, inR, outL, outR, 0.78f, 0.18f, 10.0f, 0.58f, p, f); break;
            case FXAType::Chamber2:   processReverb(inL, inR, outL, outR, 0.79f, 0.48f, 12.0f, 0.56f, p, f); break;
            case FXAType::Plate:      processReverb(inL, inR, outL, outR, 0.81f, 0.12f,  0.0f, 0.62f, p, f); break;
            case FXAType::Plate2:     processReverb(inL, inR, outL, outR, 0.79f, 0.30f,  0.0f, 0.50f, p, f); break;
            case FXAType::EarlyRefl1: processEarlyRefl(inL, inR, outL, outR, 0.7f, false, p, f); break;
            case FXAType::EarlyRefl2: processEarlyRefl(inL, inR, outL, outR, 1.2f, false, p, f); break;
            case FXAType::EarlyRefl3: processEarlyRefl(inL, inR, outL, outR, 1.8f, false, p, f); break;
            case FXAType::EarlyRefl4: processEarlyRefl(inL, inR, outL, outR, 2.5f, false, p, f); break;
            case FXAType::ReverseER:  processEarlyRefl(inL, inR, outL, outR, 2.1f, true,  p, f); break;
            case FXAType::Rain: {
                // Spatial filtered repeating taps across stereo field (manual p. 45)
                const float srF = static_cast<float>(sr);
                const float r1 = readInterp(dlyAL, dlyPosA, (0.043f + p * 0.04f) * srF);
                const float r2 = readInterp(dlyAR, dlyPosA, (0.067f + p * 0.05f) * srF);
                const float r3 = readInterp(dlyAR, dlyPosA, (0.113f + p * 0.07f) * srF);
                const float r4 = readInterp(dlyAL, dlyPosA, (0.149f + p * 0.08f) * srF);
                echoLpL = echoLpL * 0.45f + (r1 * 0.6f + r3 * 0.4f) * 0.55f;
                echoLpR = echoLpR * 0.45f + (r2 * 0.6f + r4 * 0.4f) * 0.55f;
                dlyAL[dlyPosA] = std::tanh(inL + echoLpR * (0.45f + f * 0.42f));
                dlyAR[dlyPosA] = std::tanh(inR + echoLpL * (0.45f + f * 0.42f));
                outL = r1 * 0.45f + r3 * 0.35f;
                outR = r2 * 0.45f + r4 * 0.35f;
                dlyPosA = (dlyPosA + 1) % sz;
                break;
            }
            case FXAType::Shimmer: {
                // Spatial diffusion accompanied by subtle stereo flanging (manual p. 45)
                lfoA += (0.22 + p * 0.6) / sr; if (lfoA >= 1.0) lfoA -= 1.0;
                const float mod = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoA));
                const float srF = static_cast<float>(sr);
                const float dL = (0.031f + mod * 0.009f) * srF;
                const float dR = (0.047f + (1.0f - mod) * 0.009f) * srF;
                const float rL = readInterp(dlyAL, dlyPosA, dL);
                const float rR = readInterp(dlyAR, dlyPosA, dR);
                const float diffL = allpass4Stage(rL, 0.48f, apStateAL);
                const float diffR = allpass4Stage(rR, 0.48f, apStateAR);
                dlyAL[dlyPosA] = std::tanh(inL + diffR * (0.45f + f * 0.42f));
                dlyAR[dlyPosA] = std::tanh(inR + diffL * (0.45f + f * 0.42f));
                outL = diffL * 0.72f;
                outR = diffR * 0.72f;
                dlyPosA = (dlyPosA + 1) % sz;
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
        const float f = std::clamp(fb, 0.0f, 0.94f);
        const int sz = static_cast<int>(dlyBL.size());
        if (sz < 4 || type == FXBType::Off) { outL = inL; outR = inR; return; }

        switch (type) {
            case FXBType::Fuzz: {
                // Manual p. 54: Input LPF -> Fuzz -> Output LPF -> Output Volume
                const float inCoeff  = 0.15f + p * 0.80f;
                const float outCoeff = 0.12f + (1.0f - f * 0.65f) * 0.80f;
                fuzzInLpL = fuzzInLpL + (inL - fuzzInLpL) * inCoeff;
                fuzzInLpR = fuzzInLpR + (inR - fuzzInLpR) * inCoeff;
                const float drive = 3.0f + p * 18.0f;
                const float clippedL = std::tanh(fuzzInLpL * drive);
                const float clippedR = std::tanh(fuzzInLpR * drive);
                fuzzOutLpL = fuzzOutLpL + (clippedL - fuzzOutLpL) * outCoeff;
                fuzzOutLpR = fuzzOutLpR + (clippedR - fuzzOutLpR) * outCoeff;
                outL = fuzzOutLpL * 0.72f;
                outR = fuzzOutLpR * 0.72f;
                break;
            }
            case FXBType::FuzzLite: {
                const float drive = 1.2f + p * 5.0f;
                outL = std::tanh(inL * drive);
                outR = std::tanh(inR * drive);
                break;
            }
            case FXBType::Chorus: {
                const float rate = 0.15f + p * 3.8f;
                lfoB += rate / sr; if (lfoB >= 1.0) lfoB -= 1.0;
                const float sL = std::sin(6.2831853f * static_cast<float>(lfoB));
                const float sR = -sL;
                const float dL = (0.022f + (0.005f + f * 0.011f) * sL) * static_cast<float>(sr);
                const float dR = (0.025f + (0.005f + f * 0.011f) * sR) * static_cast<float>(sr);
                const float rL = readInterp(dlyBL, dlyPosB, dL);
                const float rR = readInterp(dlyBR, dlyPosB, dR);
                dlyBL[dlyPosB] = inL + rL * f * 0.3f;
                dlyBR[dlyPosB] = inR + rR * f * 0.3f;
                outL = rL;
                outR = rR;
                dlyPosB = (dlyPosB + 1) % sz;
                break;
            }
            case FXBType::Flange: {
                const float rate = 0.1f + p * 2.8f;
                lfoB += rate / sr; if (lfoB >= 1.0) lfoB -= 1.0;
                const float sL = 0.5f + 0.5f * std::sin(6.2831853f * static_cast<float>(lfoB));
                const float sR = 0.5f + 0.5f * std::cos(6.2831853f * static_cast<float>(lfoB));
                const float dL = (0.0002f + sL * 0.012f) * static_cast<float>(sr);
                const float dR = (0.0002f + sR * 0.012f) * static_cast<float>(sr);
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
            case FXBType::CrossDelay: {
                // Manual p. 53: 0-104 ms ping-pong delay
                const float ms = 8.0f + p * (104.0f - 8.0f);
                const float dL = ms * 0.001f * static_cast<float>(sr);
                const float dR = dL * 0.78f;
                const float rL = readInterp(dlyBL, dlyPosB, dL);
                const float rR = readInterp(dlyBR, dlyPosB, dR);
                dlyBL[dlyPosB] = std::tanh(inL + rR * f);
                dlyBR[dlyPosB] = std::tanh(inR + rL * f);
                outL = rR;
                outR = rL;
                dlyPosB = (dlyPosB + 1) % sz;
                break;
            }
            case FXBType::RingMod: {
                // Manual pp. 55-56: true L x R ring modulation (sum & difference, zero carrier)
                // when param is near 0; blends optional sine carrier if param > 0.05
                if (p < 0.05f) {
                    const float rm = std::tanh(inL * inR * 3.0f);
                    outL = rm;
                    outR = rm;
                } else {
                    const float hz = 25.0f + p * p * 1200.0f;
                    ringPhase += hz / sr; if (ringPhase >= 1.0) ringPhase -= 1.0;
                    const float cL = std::sin(6.2831853f * static_cast<float>(ringPhase));
                    const float cR = std::sin(6.2831853f * static_cast<float>(ringPhase + f * 0.25f));
                    outL = inL * cL * 1.35f;
                    outR = inR * cR * 1.35f;
                }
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
    float echoLpL = 0.0f, echoLpR = 0.0f;
    float fuzzInLpL = 0.0f, fuzzInLpR = 0.0f, fuzzOutLpL = 0.0f, fuzzOutLpR = 0.0f;

    std::array<float, 4> apStateAL{}, apStateAR{}, apStateBL{}, apStateBR{};
};

} // namespace up94
