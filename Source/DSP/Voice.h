#pragma once

#include "SampleOscillator.h"
#include "ZPlaneFilter.h"
#include "FunctionGenerator.h"
#include "Envelopes.h"
#include "ModMatrix.h"

namespace up94 {

struct LayerParams {
    int cubeIndex = 0;
    const ZPlaneCube* cube = nullptr;
    float tone = 1.0f;          // Note-On: LP Tone pre-filter (0..1)
    float freq = 0.45f;         // Note-On: Frequency Tracking (Transform 1)
    float morph = 0.20f;        // Realtime: Morph Offset (sole continuous filter mod axis)
    float transform2 = 0.0f;    // Note-On: Transform 2
    float filterLevel = 1.0f;   // Note-On: Filter Level
    bool filterReverse = false; // Note-On: flips Morph, FreqTrk, and Transform 2
    EnvelopeParams ampEnv{};    // Independent Alternate Volume AHDSR (0..99)
};

struct VoiceParams {
    LayerParams primary{};
    LayerParams secondary{};
    EnvelopeParams auxEnv{};    // Shared Aux DAHDSR (Delay 0..127, A/H/D/S/R 0..99, Amount -1..+1)

    float drive = 1.0f;
    float layerMix = 0.0f;      // 0.0 = Primary only, 1.0 = Secondary only
    float lfo1RateHz = 1.8f;
    float masterGain = 0.35f;
    const ModMatrix* modMatrix = nullptr;
    std::array<FGSegment, 8> fg1Segs{};
    std::array<FGSegment, 8> fg2Segs{};
};

class Voice {
public:
    void prepare(double sampleRate) noexcept {
        sr = sampleRate;
        priOsc.prepare(sampleRate);
        secOsc.prepare(sampleRate);
        priTone.prepare(sampleRate);
        secTone.prepare(sampleRate);
        priFilter.prepare(sampleRate);
        secFilter.prepare(sampleRate);
        priEnv.prepare(sampleRate);
        secEnv.prepare(sampleRate);
        auxEnv.prepare(sampleRate);
        fg1.prepare(sampleRate);
        fg2.prepare(sampleRate);
    }

    void setPrimarySample(const std::vector<float>* data, double sourceSampleRate = 44100.0) noexcept {
        if (data != nullptr && !data->empty())
            priOsc.setSample(data, sourceSampleRate);
        else
            priOsc.clearSample();
    }

    void setSecondarySample(const std::vector<float>* data, double sourceSampleRate = 44100.0) noexcept {
        if (data != nullptr && !data->empty())
            secOsc.setSample(data, sourceSampleRate);
        else
            secOsc.clearSample();
    }

    void noteOn(int midiNote, float vel01, const VoiceParams& vp, float modWheel = 0.0f, float pitchBend = 0.0f) noexcept {
        active = true;
        note = midiNote;
        velocity = vel01;
        lfoPhase = 0.0;

        priOsc.noteOn(static_cast<float>(midiNote));
        secOsc.noteOn(static_cast<float>(midiNote));

        // UltraProteus hardware rule (FI434 Rev. A):
        // Latch Note-On filter parameters (LP Tone, FreqTrk, Transform 2, Filter Level, Reverse)
        ModSourcesState noteOnState;
        noteOnState.velocity = velocity;
        noteOnState.keyTrack = (static_cast<float>(note) - 60.0f) / 60.0f;
        noteOnState.modWheel = modWheel;
        noteOnState.pitchWheel = pitchBend;

        float freqMod = 0.0f;
        float t2Mod = 0.0f;
        if (vp.modMatrix != nullptr) {
            freqMod = vp.modMatrix->sumFor(ModDest::FilterFreq, noteOnState);
            t2Mod   = vp.modMatrix->sumFor(ModDest::FilterTransform2, noteOnState);
        }

        auto initLayer = [&](ToneLPFilter& toneF, ZPlaneFilter& zf, const LayerParams& lp) {
            toneF.reset();
            toneF.setCutoffNorm(lp.tone);
            zf.reset();
            zf.setCube(lp.cube);
            zf.setNoteOnParameters(
                std::clamp(lp.freq + freqMod, 0.0f, 1.0f),
                std::clamp(lp.transform2 + t2Mod, 0.0f, 1.0f),
                std::clamp(lp.filterLevel, 0.0f, 1.5f),
                lp.filterReverse);
            zf.setMorphRealtime(lp.morph);
        };

        initLayer(priTone, priFilter, vp.primary);
        initLayer(secTone, secFilter, vp.secondary);

        // Trigger independent Primary & Secondary AHDSR + shared Aux DAHDSR
        priEnv.noteOn(vp.primary.ampEnv);
        secEnv.noteOn(vp.secondary.ampEnv);
        auxEnv.noteOn(vp.auxEnv);

        for (int i = 0; i < 8; ++i) {
            fg1.setSegment(i, vp.fg1Segs[i]);
            fg2.setSegment(i, vp.fg2Segs[i]);
        }
        fg1.noteOn(midiNote, static_cast<int>(vel01 * 127.0f));
        fg2.noteOn(midiNote, static_cast<int>(vel01 * 127.0f));
    }

    void noteOff() noexcept {
        priEnv.noteOff();
        secEnv.noteOff();
        auxEnv.noteOff();
        fg1.noteOff();
        fg2.noteOff();
    }

    bool isActive() const noexcept { return active; }
    int getNote() const noexcept { return note; }

    float processSample(const VoiceParams& vp, float modWheel, float pitchBend) noexcept {
        if (!active) return 0.0f;

        const float env1 = priEnv.processSample();
        const float env2 = secEnv.processSample();
        const float aux  = auxEnv.processSample();

        if (!priEnv.isActive() && !secEnv.isActive()) {
            active = false;
            return 0.0f;
        }

        // LFO1 sine
        lfoPhase += vp.lfo1RateHz / sr;
        if (lfoPhase >= 1.0) lfoPhase -= 1.0;
        const float lfo1 = std::sin(6.2831853071795864769f * static_cast<float>(lfoPhase));

        ModSourcesState st;
        st.fg1 = fg1.processSample();
        st.fg2 = fg2.processSample();
        st.auxEnv = aux;
        st.lfo1 = lfo1;
        st.velocity = velocity;
        st.keyTrack = (static_cast<float>(note) - 60.0f) / 60.0f;
        st.modWheel = modWheel;
        st.pitchWheel = pitchBend;

        // STRICT HARDWARE RULE: Only Morph is modulated continuously in real time.
        // LP Tone, Freq (Transform 1), Transform 2, Filter Level, and Reverse stay latched from Note-On.
        float morphMod = 0.0f;
        float pitchMod = pitchBend * 2.0f;
        if (vp.modMatrix != nullptr) {
            morphMod = vp.modMatrix->sumFor(ModDest::FilterMorph, st);
            pitchMod += vp.modMatrix->sumFor(ModDest::Pitch, st);
        }

        // Independent Primary Signal Path: OSC -> LP Tone -> 14-Pole Z-Plane -> Alt Vol AHDSR
        const float raw1 = priOsc.processSample(pitchMod);
        const float t1   = priTone.processSample(raw1);
        priFilter.setCube(vp.primary.cube);
        priFilter.setDrive(vp.drive);
        priFilter.setMorphRealtime(vp.primary.morph + morphMod);
        const float out1 = priFilter.processSample(t1) * env1;

        // Independent Secondary Signal Path: OSC -> LP Tone -> 14-Pole Z-Plane -> Alt Vol AHDSR
        const float raw2 = secOsc.processSample(pitchMod);
        const float t2   = secTone.processSample(raw2);
        secFilter.setCube(vp.secondary.cube);
        secFilter.setDrive(vp.drive);
        secFilter.setMorphRealtime(vp.secondary.morph + morphMod);
        const float out2 = secFilter.processSample(t2) * env2;

        const float mixed = out1 * (1.0f - vp.layerMix) + out2 * vp.layerMix;
        return mixed * velocity * vp.masterGain;
    }

private:
    double sr = 44100.0;
    bool active = false;
    int note = 60;
    float velocity = 1.0f;
    double lfoPhase = 0.0;

    // Primary Layer
    SampleOscillator priOsc;
    ToneLPFilter priTone;
    ZPlaneFilter priFilter;
    DAHDSREnvelope priEnv;

    // Secondary Layer
    SampleOscillator secOsc;
    ToneLPFilter secTone;
    ZPlaneFilter secFilter;
    DAHDSREnvelope secEnv;

    // Shared Modulation Sources
    DAHDSREnvelope auxEnv;
    FunctionGenerator fg1, fg2;
};

} // namespace up94
