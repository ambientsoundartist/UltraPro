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
    float lfo1RateHz = 1.6f;
    float lfo2RateHz = 0.7f;
    float masterGain = 0.35f;
    const ModMatrix* modMatrix = nullptr;
    std::array<FGSegment, 8> fg1Segs{};
    std::array<FGSegment, 8> fg2Segs{};
};

struct GlobalMidiState {
    float modWheel = 0.0f;
    float aftertouch = 0.0f;
    float pitchBend = 0.0f;
    float midiA = 0.0f;
    float midiB = 0.0f;
    float midiC = 0.0f;
    float midiD = 0.0f;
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

    void noteOn(int midiNote, float vel01, const VoiceParams& vp, const GlobalMidiState& midi = {}) noexcept {
        active = true;
        note = midiNote;
        velocity = vel01;
        lfo1Phase = 0.0;
        lfo2Phase = 0.0;

        priOsc.noteOn(static_cast<float>(midiNote));
        secOsc.noteOn(static_cast<float>(midiNote));

        // Build Note-On source snapshot (strictly latched for voice lifetime)
        ModSourcesState st;
        st.velocity   = velocity;
        st.keyTrack   = (static_cast<float>(note) - 60.0f) / 60.0f;
        st.pitchWheel = midi.pitchBend;
        st.modWheel   = midi.modWheel;
        st.midiA      = midi.midiA;
        st.midiB      = midi.midiB;
        st.midiC      = midi.midiC;
        st.midiD      = midi.midiD;

        const auto* mm = vp.modMatrix;
        auto sumN = [&](NoteOnDest d) { return (mm != nullptr) ? mm->sumNoteOn(d, st) : 0.0f; };

        latchedPriPitch = sumN(NoteOnDest::PriPitch) * 12.0f;
        latchedSecPitch = sumN(NoteOnDest::SecPitch) * 12.0f;
        latchedLayerMixOffset = sumN(NoteOnDest::LayerMix);

        // Initialize Primary Layer (Note-On latched Tone, Freq, Xform2, Level, Reverse)
        priTone.reset();
        priTone.setCutoffNorm(std::clamp(vp.primary.tone + sumN(NoteOnDest::PriTone), 0.0f, 1.0f));
        priFilter.reset();
        priFilter.setCube(vp.primary.cube);
        priFilter.setNoteOnParameters(
            std::clamp(vp.primary.freq + sumN(NoteOnDest::PriFilterFreq), 0.0f, 1.0f),
            std::clamp(vp.primary.transform2 + sumN(NoteOnDest::PriTransform2), 0.0f, 1.0f),
            std::clamp(vp.primary.filterLevel + sumN(NoteOnDest::PriFilterLevel), 0.0f, 1.5f),
            vp.primary.filterReverse);
        priFilter.setMorphRealtime(vp.primary.morph);

        // Initialize Secondary Layer (Note-On latched Tone, Freq, Xform2, Level, Reverse)
        secTone.reset();
        secTone.setCutoffNorm(std::clamp(vp.secondary.tone + sumN(NoteOnDest::SecTone), 0.0f, 1.0f));
        secFilter.reset();
        secFilter.setCube(vp.secondary.cube);
        secFilter.setNoteOnParameters(
            std::clamp(vp.secondary.freq + sumN(NoteOnDest::SecFilterFreq), 0.0f, 1.0f),
            std::clamp(vp.secondary.transform2 + sumN(NoteOnDest::SecTransform2), 0.0f, 1.0f),
            std::clamp(vp.secondary.filterLevel + sumN(NoteOnDest::SecFilterLevel), 0.0f, 1.5f),
            vp.secondary.filterReverse);
        secFilter.setMorphRealtime(vp.secondary.morph);

        // Trigger independent Primary & Secondary AHDSR with Note-On envelope modulation
        EnvelopeParams priE = vp.primary.ampEnv;
        priE.attack  = std::clamp(priE.attack  + sumN(NoteOnDest::PriAttack)  * 99.0f, 0.0f, 99.0f);
        priE.decay   = std::clamp(priE.decay   + sumN(NoteOnDest::PriDecay)   * 99.0f, 0.0f, 99.0f);
        priE.release = std::clamp(priE.release + sumN(NoteOnDest::PriRelease) * 99.0f, 0.0f, 99.0f);
        priEnv.noteOn(priE);

        EnvelopeParams secE = vp.secondary.ampEnv;
        secE.attack  = std::clamp(secE.attack  + sumN(NoteOnDest::SecAttack)  * 99.0f, 0.0f, 99.0f);
        secE.decay   = std::clamp(secE.decay   + sumN(NoteOnDest::SecDecay)   * 99.0f, 0.0f, 99.0f);
        secE.release = std::clamp(secE.release + sumN(NoteOnDest::SecRelease) * 99.0f, 0.0f, 99.0f);
        secEnv.noteOn(secE);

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

    float processSample(const VoiceParams& vp, const GlobalMidiState& midi) noexcept {
        if (!active) return 0.0f;

        const float env1 = priEnv.processSample();
        const float env2 = secEnv.processSample();
        const float aux  = auxEnv.processSample();

        if (!priEnv.isActive() && !secEnv.isActive()) {
            active = false;
            return 0.0f;
        }

        const auto* mm = vp.modMatrix;
        // Advance LFO1 & LFO2 with optional Realtime rate modulation
        ModSourcesState preLfo;
        preLfo.fg1 = fg1.processSample();
        preLfo.fg2 = fg2.processSample();
        preLfo.auxEnv = aux;
        preLfo.modWheel = midi.modWheel;
        preLfo.aftertouch = midi.aftertouch;
        preLfo.pitchWheel = midi.pitchBend;
        preLfo.midiA = midi.midiA;
        preLfo.midiB = midi.midiB;
        preLfo.midiC = midi.midiC;
        preLfo.midiD = midi.midiD;

        const float r1Mod = (mm != nullptr) ? mm->sumRealtime(RealtimeDest::LFO1Rate, preLfo) : 0.0f;
        const float r2Mod = (mm != nullptr) ? mm->sumRealtime(RealtimeDest::LFO2Rate, preLfo) : 0.0f;
        const float r1 = std::clamp(vp.lfo1RateHz + r1Mod * 12.0f, 0.05f, 25.0f);
        const float r2 = std::clamp(vp.lfo2RateHz + r2Mod * 12.0f, 0.05f, 25.0f);

        lfo1Phase += r1 / sr;
        if (lfo1Phase >= 1.0) lfo1Phase -= 1.0;
        lfo2Phase += r2 / sr;
        if (lfo2Phase >= 1.0) lfo2Phase -= 1.0;

        preLfo.lfo1 = std::sin(6.2831853071795864769f * static_cast<float>(lfo1Phase));
        preLfo.lfo2 = std::sin(6.2831853071795864769f * static_cast<float>(lfo2Phase));

        auto sumR = [&](RealtimeDest d) { return (mm != nullptr) ? mm->sumRealtime(d, preLfo) : 0.0f; };

        const float priPitch = midi.pitchBend * 2.0f + latchedPriPitch + sumR(RealtimeDest::PriPitch) * 12.0f;
        const float secPitch = midi.pitchBend * 2.0f + latchedSecPitch + sumR(RealtimeDest::SecPitch) * 12.0f;

        // STRICT HARDWARE RULE: Only Morph is modulated continuously in real time.
        const float priMorphMod = sumR(RealtimeDest::PriMorph);
        const float secMorphMod = sumR(RealtimeDest::SecMorph);

        const float mix = std::clamp(vp.layerMix + latchedLayerMixOffset + sumR(RealtimeDest::LayerMix), 0.0f, 1.0f);
        const float ampMod = std::clamp(1.0f + sumR(RealtimeDest::AmpVolume), 0.0f, 2.0f);

        // Primary Signal Path: WAV -> LP Tone* -> 14-Pole Z-Plane -> Alt Vol AHDSR
        const float out1 = priFilter.processSample(
            priTone.processSample(priOsc.processSample(priPitch))) * env1;
        priFilter.setCube(vp.primary.cube);
        priFilter.setDrive(vp.drive);
        priFilter.setMorphRealtime(vp.primary.morph + priMorphMod);

        // Secondary Signal Path: WAV -> LP Tone* -> 14-Pole Z-Plane -> Alt Vol AHDSR
        const float out2 = secFilter.processSample(
            secTone.processSample(secOsc.processSample(secPitch))) * env2;
        secFilter.setCube(vp.secondary.cube);
        secFilter.setDrive(vp.drive);
        secFilter.setMorphRealtime(vp.secondary.morph + secMorphMod);

        const float mixed = out1 * (1.0f - mix) + out2 * mix;
        return mixed * velocity * vp.masterGain * ampMod;
    }

private:
    double sr = 44100.0;
    bool active = false;
    int note = 60;
    float velocity = 1.0f;
    double lfo1Phase = 0.0;
    double lfo2Phase = 0.0;

    // Latched Note-On modulation offsets
    float latchedPriPitch = 0.0f;
    float latchedSecPitch = 0.0f;
    float latchedLayerMixOffset = 0.0f;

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
