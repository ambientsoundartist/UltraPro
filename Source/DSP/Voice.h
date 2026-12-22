#pragma once

#include "SampleOscillator.h"
#include "ZPlaneFilter.h"
#include "FunctionGenerator.h"
#include "ModMatrix.h"

namespace up94 {

struct VoiceParams {
    float freq = 0.5f;
    float morph = 0.0f;
    float transform2 = 0.0f;
    float drive = 1.0f;
    float layerMix = 0.5f;
    float lfo1RateHz = 1.8f;
    float masterGain = 0.25f;
    int cubeIndex = 0;
    int primaryWave = 0;
    int secondaryWave = 1;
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

    void setUserSample(const std::vector<float>* data) noexcept {
        osc1.setUserSample(data);
        osc2.setUserSample(data);
    }

    void noteOn(int midiNote, float vel01, const VoiceParams& vp) noexcept {
        active = true;
        note = midiNote;
        velocity = vel01;
        ampEnv = 0.0f;
        gate = true;
        lfoPhase = 0.0;
        osc1.noteOn(static_cast<float>(midiNote), static_cast<SampleOscillator::WaveType>(vp.primaryWave));
        osc2.noteOn(static_cast<float>(midiNote) - 0.07f, static_cast<SampleOscillator::WaveType>(vp.secondaryWave));
        filter.reset();
        filter.setCube(vp.cube);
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

        float freqMod = 0.0f, morphMod = 0.0f, t2Mod = 0.0f, pitchMod = pitchBend * 2.0f;
        if (vp.modMatrix != nullptr) {
            freqMod  = vp.modMatrix->sumFor(ModDest::FilterFreq, st);
            morphMod = vp.modMatrix->sumFor(ModDest::FilterMorph, st);
            t2Mod    = vp.modMatrix->sumFor(ModDest::FilterTransform2, st);
            pitchMod += vp.modMatrix->sumFor(ModDest::Pitch, st);
        }

        const float raw1 = osc1.processSample(pitchMod);
        const float raw2 = osc2.processSample(pitchMod);
        const float mixed = raw1 * (1.0f - vp.layerMix) + raw2 * vp.layerMix;

        filter.setCube(vp.cube);
        filter.setDrive(vp.drive);
        filter.setCoordinates(vp.freq + freqMod, vp.morph + morphMod, vp.transform2 + t2Mod);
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

    SampleOscillator osc1, osc2;
    ZPlaneFilter filter;
    FunctionGenerator fg1, fg2;
};

} // namespace up94
