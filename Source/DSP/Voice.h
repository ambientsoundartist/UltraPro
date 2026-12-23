#pragma once

#include "SampleOscillator.h"
#include "ZPlaneFilter.h"
#include "FunctionGenerator.h"
#include "ModMatrix.h"

namespace up94 {

struct VoiceParams {
    float freq = 0.5f;          // Note-On: Frequency Tracking (Transform 1)
    float morph = 0.0f;         // Realtime: Morph Offset (sole continuous filter mod axis)
    float transform2 = 0.0f;    // Note-On: Transform 2
    float filterLevel = 1.0f;   // Note-On: Filter Level
    bool filterReverse = false; // Note-On: flips Morph, FreqTrk, and Transform 2
    float drive = 1.0f;
    float layerMix = 0.0f;      // 0.0 = Primary WAV only, 1.0 = Secondary WAV only
    float lfo1RateHz = 1.8f;
    float masterGain = 0.25f;
    int cubeIndex = 0;
    const ZPlaneCube* cube = nullptr;
    const ModMatrix* modMatrix = nullptr;
    std::array<FGSegment, 8> fg1Segs{};
    std::array<FGSegment, 8> fg2Segs{};
};

class Voice {
public:
    void prepare(double sampleRate) noexcept {
        sr = sampleRate;
        osc1.prepare(sampleRate);
        osc2.prepare(sampleRate);
        filter.prepare(sampleRate);
        fg1.prepare(sampleRate);
        fg2.prepare(sampleRate);
    }

    void setPrimarySample(const std::vector<float>* data, double sourceSampleRate = 44100.0) noexcept {
        if (data != nullptr && !data->empty())
            osc1.setSample(data, sourceSampleRate);
        else
            osc1.clearSample();
    }

    void setSecondarySample(const std::vector<float>* data, double sourceSampleRate = 44100.0) noexcept {
        if (data != nullptr && !data->empty())
            osc2.setSample(data, sourceSampleRate);
        else
            osc2.clearSample();
    }

    void noteOn(int midiNote, float vel01, const VoiceParams& vp, float modWheel = 0.0f, float pitchBend = 0.0f) noexcept {
        active = true;
        note = midiNote;
        velocity = vel01;
        ampEnv = 0.0f;
        gate = true;
        lfoPhase = 0.0;
        osc1.noteOn(static_cast<float>(midiNote));
        osc2.noteOn(static_cast<float>(midiNote));

        // UltraProteus hardware rule (FI434 Rev. A):
        // Latch Note-On filter parameters (FreqTrk, Transform 2, Filter Level, Reverse)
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

        latchedFreq = std::clamp(vp.freq + freqMod, 0.0f, 1.0f);
        latchedTransform2 = std::clamp(vp.transform2 + t2Mod, 0.0f, 1.0f);
        latchedFilterLevel = std::clamp(vp.filterLevel, 0.0f, 1.5f);
        latchedReverse = vp.filterReverse;

        filter.reset();
        filter.setCube(vp.cube);
        filter.setNoteOnParameters(latchedFreq, latchedTransform2, latchedFilterLevel, latchedReverse);
        filter.setMorphRealtime(vp.morph);

        for (int i = 0; i < 8; ++i) {
            fg1.setSegment(i, vp.fg1Segs[i]);
            fg2.setSegment(i, vp.fg2Segs[i]);
        }
        fg1.noteOn(midiNote, static_cast<int>(vel01 * 127.0f));
        fg2.noteOn(midiNote, static_cast<int>(vel01 * 127.0f));
    }

    void noteOff() noexcept {
        gate = false;
        fg1.noteOff();
        fg2.noteOff();
    }

    bool isActive() const noexcept { return active; }
    int getNote() const noexcept { return note; }

    float processSample(const VoiceParams& vp, float modWheel, float pitchBend) noexcept {
        if (!active) return 0.0f;

        // Simple snappy amp envelope
        const float envTarget = gate ? 1.0f : 0.0f;
        const float coeff = gate ? 0.008f : 0.00045f;
        ampEnv += (envTarget - ampEnv) * coeff;
        if (!gate && ampEnv < 0.0005f) {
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
        st.lfo1 = lfo1;
        st.velocity = velocity;
        st.keyTrack = (static_cast<float>(note) - 60.0f) / 60.0f;
        st.modWheel = modWheel;
        st.pitchWheel = pitchBend;

        // STRICT HARDWARE RULE: Only Morph is modulated continuously in real time.
        // Freq (Transform 1), Transform 2, Filter Level, and Reverse remain latched from Note-On.
        float morphMod = 0.0f;
        float pitchMod = pitchBend * 2.0f;
        if (vp.modMatrix != nullptr) {
            morphMod = vp.modMatrix->sumFor(ModDest::FilterMorph, st);
            pitchMod += vp.modMatrix->sumFor(ModDest::Pitch, st);
        }

        const float raw1 = osc1.processSample(pitchMod);
        const float raw2 = osc2.processSample(pitchMod);
        const float mixed = raw1 * (1.0f - vp.layerMix) + raw2 * vp.layerMix;

        filter.setCube(vp.cube);
        filter.setDrive(vp.drive);
        filter.setMorphRealtime(vp.morph + morphMod);
        return filter.processSample(mixed) * ampEnv * velocity * vp.masterGain;
    }

private:
    double sr = 44100.0;
    bool active = false;
    bool gate = false;
    int note = 60;
    float velocity = 1.0f;
    float ampEnv = 0.0f;
    double lfoPhase = 0.0;

    // Latched Note-On filter state
    float latchedFreq = 0.5f;
    float latchedTransform2 = 0.0f;
    float latchedFilterLevel = 1.0f;
    bool latchedReverse = false;

    SampleOscillator osc1, osc2;
    ZPlaneFilter filter;
    FunctionGenerator fg1, fg2;
};

} // namespace up94
