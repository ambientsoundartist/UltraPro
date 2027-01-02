#pragma once

#include "SampleOscillator.h"
#include "MultiSample.h"
#include "ZPlaneFilter.h"
#include "FunctionGenerator.h"
#include "Envelopes.h"
#include "ModMatrix.h"
#include "LFO.h"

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
    SamplePlayParams sample{};  // Start, Loop, Reverse, Transpose, Pan
    int portRate = 0;           // 0 = Off, 1..127 = Portamento glide rate (higher = slower)
    int portShape = 0;          // 0 = Lin, 1..8 = Ex1..Ex8 convex exponential
};

inline float portamentoShapeCurve(float u, int shape) noexcept {
    u = std::clamp(u, 0.0f, 1.0f);
    if (shape <= 0) return u;
    const float k = 0.65f * static_cast<float>(std::clamp(shape, 1, 8));
    const float denom = 1.0f - std::exp(-k);
    return (denom > 1e-6f) ? ((1.0f - std::exp(-k * u)) / denom) : u;
}

inline double portamentoDurationSec(int rate) noexcept {
    if (rate <= 0) return 0.0;
    const double t = static_cast<double>(std::clamp(rate, 1, 127) - 1) / 126.0;
    return 0.005 * std::pow(700.0, t); // 5 ms (rate 1) .. 3.5 s (rate 127)
}

// v0.9.12 UltraProteus Velocity Curves (Preset Menu, matching manual graphs):
// 0 = Off (linear), 1 = Global (linear default),
// 2 = Curve 1 (deep exp), 3 = Curve 2 (mod exp),
// 4 = Curve 3 (S-curve), 5 = Curve 4 (boosted, hits 127 around vel 105)
inline float applyVelocityCurve(float vel01, int curveIdx) noexcept {
    const float v = std::clamp(vel01, 0.0f, 1.0f);
    switch (curveIdx) {
        case 2: // Curve 1: soft low end, steep above ~80/127
            return std::pow(v, 2.55f);
        case 3: // Curve 2: moderate exponential
            return std::pow(v, 1.90f);
        case 4: { // Curve 3: S-curve (quick rise, flat mid, steep top)
            const float a = std::clamp(v * 2.0f, 0.0f, 1.0f);
            if (v < 0.5f) {
                return 0.54f * (1.0f - std::pow(1.0f - a, 2.2f));
            }
            const float b = (v - 0.5f) * 2.0f;
            return 0.54f + 0.46f * (0.36f * b + 0.64f * b * b * b);
        }
        case 5: { // Curve 4: reaches max at ~105/127 (0.827) with subtle mid dip
            const float x = v / 0.827f;
            if (x >= 1.0f) return 1.0f;
            const float dip = -0.06f * std::sin(6.2831853f * x);
            return std::clamp(x + dip, 0.0f, 1.0f);
        }
        case 0: // Off
        case 1: // Global (linear default)
        default:
            return v;
    }
}

struct VoiceParams {
    LayerParams primary{};
    LayerParams secondary{};
    EnvelopeParams auxEnv{};    // Shared Aux DAHDSR (Delay 0..127, A/H/D/S/R 0..99, Amount -1..+1)

    float drive = 1.0f;
    float layerMix = 0.0f;      // 0.0 = Primary only, 1.0 = Secondary only
    // v0.9.7 Crossfade / Cross-Switch (Preset Menu pp. 111-113)
    int xfadeMode = 0;          // 0 = Off, 1 = X-Fade, 2 = X-Switch
    int xfadeDir  = 0;          // 0 = Pri -> Sec, 1 = Sec -> Pri
    float xfadeBal = 64.0f;     // 0..127 (64 = equal volume at 0 mod)
    float xfadeAmt = 128.0f;    // 0..255 (larger = wider/gentler fade)
    float xswPoint = 64.0f;     // 0..127 (64 = E3) Note-On threshold for X-Switch
    // v0.9.12 Controllers & Expression (Preset Menu)
    float pitchBendRangeSt = 2.0f; // 0..12 semitones (Global resolves to 2.0f)
    float pressureScale = 1.0f;    // -128..+127 / 127.0f (scales Mono & Poly Pressure pre-cord)
    bool fsSustainPri = false;
    bool fsSustainSec = false;
    bool fsAltEnvPri  = false;
    bool fsAltEnvSec  = false;
    bool fsAltRelPri  = false;
    bool fsAltRelSec  = false;
    bool fsXSwitchActive = false;
    bool fsXSwitchControlled = false;
    bool fsPortGatePri = false;
    bool fsPortGateSec = false;
    bool fsPortAllowPri = true;
    bool fsPortAllowSec = true;
    float lfo1RateHz = 1.6f;
    float lfo2RateHz = 0.7f;
    LFOParams lfo1{};
    LFOParams lfo2{};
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
    bool footsw1 = false; // CC64
    bool footsw2 = false; // CC65
    bool footsw3 = false; // CC66
};

class Voice {
public:
    void prepare(double sampleRate) noexcept {
        sr = sampleRate;
        priOsc.prepare(sampleRate);
        priOsc2.prepare(sampleRate);
        secOsc.prepare(sampleRate);
        secOsc2.prepare(sampleRate);
        priToneL.prepare(sampleRate);
        priToneR.prepare(sampleRate);
        secToneL.prepare(sampleRate);
        secToneR.prepare(sampleRate);
        priFilterL.prepare(sampleRate);
        priFilterR.prepare(sampleRate);
        secFilterL.prepare(sampleRate);
        secFilterR.prepare(sampleRate);
        priEnv.prepare(sampleRate);
        secEnv.prepare(sampleRate);
        auxEnv.prepare(sampleRate);
        fg1.prepare(sampleRate);
        fg2.prepare(sampleRate);
        lfo1Gen.prepare(sampleRate);
        lfo2Gen.prepare(sampleRate);
    }

    void setPrimaryMultiSample(const MultiSample* ms) noexcept {
        // Always detach raw oscillator pointers before replacing/freeing MultiSample zones
        priOsc.clearSample();
        priOsc2.clearSample();
        priMulti = ms;
        active = false;
    }

    void setSecondaryMultiSample(const MultiSample* ms) noexcept {
        // Always detach raw oscillator pointers before replacing/freeing MultiSample zones
        secOsc.clearSample();
        secOsc2.clearSample();
        secMulti = ms;
        active = false;
    }

    void setPrimarySample(const std::vector<float>* dataL, double sourceSampleRate = 44100.0,
                          double rootMidiNote = 60.0, const SampleLoopInfo& loop = {},
                          const std::vector<float>* dataR = nullptr) noexcept {
        priMulti = nullptr;
        if (dataL != nullptr && !dataL->empty()) {
            priOsc.setSample(dataL, sourceSampleRate, rootMidiNote, loop, dataR);
            priOsc2.setSample(dataL, sourceSampleRate, rootMidiNote, loop, dataR);
        } else {
            priOsc.clearSample();
            priOsc2.clearSample();
        }
    }

    void setSecondarySample(const std::vector<float>* dataL, double sourceSampleRate = 44100.0,
                            double rootMidiNote = 60.0, const SampleLoopInfo& loop = {},
                            const std::vector<float>* dataR = nullptr) noexcept {
        secMulti = nullptr;
        if (dataL != nullptr && !dataL->empty()) {
            secOsc.setSample(dataL, sourceSampleRate, rootMidiNote, loop, dataR);
            secOsc2.setSample(dataL, sourceSampleRate, rootMidiNote, loop, dataR);
        } else {
            secOsc.clearSample();
            secOsc2.clearSample();
        }
    }

    void setPolyPressure(float pressure01) noexcept {
        polyPressure = std::clamp(pressure01, 0.0f, 1.0f);
    }

    void noteOn(int midiNote, float vel01, const VoiceParams& vp, const GlobalMidiState& midi = {}, int portFromNote = -1) noexcept {
        polyPressure = 0.0f;
        priSustainHeld = false;
        secSustainHeld = false;
        keyHeld = true;
        active = true;
        declickSamples = 0;
        ctrlCountdown = 0;
        lastA1 = -10.0f; lastA2 = -10.0f;
        note = midiNote;
        velocity = vel01;
        lastLfo1 = 0.0f;
        lastLfo2 = 0.0f;
        LFOParams p1 = vp.lfo1; p1.rateHz = vp.lfo1RateHz;
        LFOParams p2 = vp.lfo2; p2.rateHz = vp.lfo2RateHz;
        const uint32_t seedBase = static_cast<uint32_t>(midiNote * 7919 + static_cast<int>(vel01 * 127.0f) * 131 + noteCounter++);
        lfo1Gen.noteOn(p1, seedBase ^ 0xA5A5A5A5u);
        lfo2Gen.noteOn(p2, seedBase ^ 0x5A5A5A5Au);

        // Build Note-On source snapshot (strictly latched for voice lifetime)
        ModSourcesState st;
        st.velocity   = velocity;
        st.keyTrack   = (static_cast<float>(note) - 60.0f) / 60.0f;
        st.pitchWheel = midi.pitchBend;
        st.modWheel   = midi.modWheel;
        st.aftertouch = midi.aftertouch;
        st.midiA      = midi.midiA;
        st.midiB      = midi.midiB;
        st.midiC      = midi.midiC;
        st.midiD      = midi.midiD;

        const auto* mm = vp.modMatrix;
        auto sumN = [&](NoteOnDest d) { return (mm != nullptr) ? mm->sumNoteOn(d, st) : 0.0f; };

        const float bothPitchN = sumN(NoteOnDest::Pitch);
        latchedPriPitch = (sumN(NoteOnDest::PriPitch) + bothPitchN) * 12.0f;
        latchedSecPitch = (sumN(NoteOnDest::SecPitch) + bothPitchN) * 12.0f;

        const float bothVolN = sumN(NoteOnDest::Volume);
        latchedPriVolMod = bothVolN + sumN(NoteOnDest::PriVolume);
        latchedSecVolMod = bothVolN + sumN(NoteOnDest::SecVolume);

        const float bothPanN = sumN(NoteOnDest::Pan);
        latchedPriPanMod = bothPanN + sumN(NoteOnDest::PriPan);
        latchedSecPanMod = bothPanN + sumN(NoteOnDest::SecPan);

        const float bothMorphN = sumN(NoteOnDest::Morph);
        latchedPriMorphOff = bothMorphN + sumN(NoteOnDest::PriMorph);
        latchedSecMorphOff = bothMorphN + sumN(NoteOnDest::SecMorph);

        latchedLfo1AmtN  = sumN(NoteOnDest::LFO1Amt);
        latchedLfo1RateN = sumN(NoteOnDest::LFO1Rate);
        latchedLfo2AmtN  = sumN(NoteOnDest::LFO2Amt);
        latchedLfo2RateN = sumN(NoteOnDest::LFO2Rate);
        latchedFg1AmtN   = sumN(NoteOnDest::FG1Amt);
        latchedFg2AmtN   = sumN(NoteOnDest::FG2Amt);
        latchedAuxAmtN   = sumN(NoteOnDest::AuxAmt);

        latchedLayerMixOffset = sumN(NoteOnDest::LayerMix);
        latchedXFadeMod       = sumN(NoteOnDest::Crossfade);
        if (vp.xfadeMode == 2 && mm != nullptr) {
            const float swVal = mm->evalXSwitchNoteOn(st, midiNote, vel01);
            bool hit = (swVal >= 0.0f) ? (swVal >= (vp.xswPoint / 127.0f)) : (vp.xfadeBal >= 64.0f);
            if (vp.xfadeDir == 1) hit = !hit;
            latchedXSwitchMix = hit ? 1.0f : 0.0f;
        } else {
            latchedXSwitchMix = 0.0f;
        }

        // v0.9.6/v0.9.8/v0.9.12 Portamento glide setup (Note-On Port Rate mod + Footswitch gate)
        const float bothPortN = sumN(NoteOnDest::PortRate);
        const int priPortR = vp.fsPortAllowPri
            ? std::clamp(vp.primary.portRate + static_cast<int>((bothPortN + sumN(NoteOnDest::PriPortRate)) * 127.0f), 0, 127)
            : 0;
        const double priDur = portamentoDurationSec(priPortR);
        if (portFromNote >= 0 && portFromNote != midiNote && priDur > 0.0 && !vp.primary.sample.nonTranspose) {
            priPortStartOffset = static_cast<float>(portFromNote - midiNote);
            priPortDur = static_cast<float>(priDur);
            priPortElapsed = 0.0f;
            priPortShape = vp.primary.portShape;
        } else {
            priPortStartOffset = 0.0f;
            priPortDur = 0.0f;
            priPortElapsed = 0.0f;
        }

        const int secPortR = vp.fsPortAllowSec
            ? std::clamp(vp.secondary.portRate + static_cast<int>((bothPortN + sumN(NoteOnDest::SecPortRate)) * 127.0f), 0, 127)
            : 0;
        const double secDur = portamentoDurationSec(secPortR);
        if (portFromNote >= 0 && portFromNote != midiNote && secDur > 0.0 && !vp.secondary.sample.nonTranspose) {
            secPortStartOffset = static_cast<float>(portFromNote - midiNote);
            secPortDur = static_cast<float>(secDur);
            secPortElapsed = 0.0f;
            secPortShape = vp.secondary.portShape;
        } else {
            secPortStartOffset = 0.0f;
            secPortDur = 0.0f;
            secPortElapsed = 0.0f;
        }

        // v1.1.0 MultiSample zone lookup (zero extra per-sample CPU; 1-zone WAVs match v1.0.0)
        const int vel127 = std::clamp(static_cast<int>(std::llround(vel01 * 127.0f)), 0, 127);
        priZoneGain = 1.0f; priZonePan = 0.0f;
        secZoneGain = 1.0f; secZonePan = 0.0f;
        float priZoneTune = 0.0f, secZoneTune = 0.0f;

        // Sample Start* Note-On modulation
        const float bothStartN = sumN(NoteOnDest::SampleStart);
        SamplePlayParams priSmp = vp.primary.sample;
        priSmp.startOffset01 = std::clamp(priSmp.startOffset01 + bothStartN + sumN(NoteOnDest::PriSampleStart), 0.0f, 0.99f);
        if (priMulti != nullptr && !priMulti->isEmpty()) {
            const SampleZone* z = priMulti->findZone(midiNote, vel127);
            if (z != nullptr) {
                priOsc.setSample(&z->dataL, z->sampleRate, z->rootMidiNote, z->loop, z->isStereo() ? &z->dataR : nullptr);
                priOsc2.setSample(&z->dataL, z->sampleRate, z->rootMidiNote, z->loop, z->isStereo() ? &z->dataR : nullptr);
                priZoneGain = z->gainLinear;
                priZonePan  = z->panOffset;
                priZoneTune = z->tuneCents;
                if (z->hasExplicitLoopMode && !z->loopEnabledOverride) priSmp.loopEnabled = false;
            } else {
                priOsc.clearSample();
                priOsc2.clearSample();
            }
        }
        priDoubleActive = (priSmp.doubleDetune > 0);
        const float priDetuneCents = priDoubleActive ? static_cast<float>(priSmp.doubleDetune) * 1.5f : 0.0f;
        priOsc.noteOn(static_cast<float>(midiNote), priSmp, priZoneTune - priDetuneCents);
        if (priDoubleActive)
            priOsc2.noteOn(static_cast<float>(midiNote), priSmp, priZoneTune + priDetuneCents);

        SamplePlayParams secSmp = vp.secondary.sample;
        secSmp.startOffset01 = std::clamp(secSmp.startOffset01 + bothStartN + sumN(NoteOnDest::SecSampleStart), 0.0f, 0.99f);
        if (secMulti != nullptr && !secMulti->isEmpty()) {
            const SampleZone* z = secMulti->findZone(midiNote, vel127);
            if (z != nullptr) {
                secOsc.setSample(&z->dataL, z->sampleRate, z->rootMidiNote, z->loop, z->isStereo() ? &z->dataR : nullptr);
                secOsc2.setSample(&z->dataL, z->sampleRate, z->rootMidiNote, z->loop, z->isStereo() ? &z->dataR : nullptr);
                secZoneGain = z->gainLinear;
                secZonePan  = z->panOffset;
                secZoneTune = z->tuneCents;
                if (z->hasExplicitLoopMode && !z->loopEnabledOverride) secSmp.loopEnabled = false;
            } else {
                secOsc.clearSample();
                secOsc2.clearSample();
            }
        }
        secDoubleActive = (secSmp.doubleDetune > 0);
        const float secDetuneCents = secDoubleActive ? static_cast<float>(secSmp.doubleDetune) * 1.5f : 0.0f;
        secOsc.noteOn(static_cast<float>(midiNote), secSmp, secZoneTune - secDetuneCents);
        if (secDoubleActive)
            secOsc2.noteOn(static_cast<float>(midiNote), secSmp, secZoneTune + secDetuneCents);

        const float bothToneN   = sumN(NoteOnDest::Tone);
        const float bothFreqN   = sumN(NoteOnDest::FilterFreq);
        const float bothXform2N = sumN(NoteOnDest::FilterTransform2);
        const float bothLevelN  = sumN(NoteOnDest::FilterLevel);

        const float priToneVal = std::clamp(vp.primary.tone + bothToneN + sumN(NoteOnDest::PriTone), 0.0f, 1.0f);
        const float priFreqVal = std::clamp(vp.primary.freq + bothFreqN + sumN(NoteOnDest::PriFilterFreq), 0.0f, 1.0f);
        const float priX2Val   = std::clamp(vp.primary.transform2 + bothXform2N + sumN(NoteOnDest::PriTransform2), 0.0f, 1.0f);
        const float priLvlVal  = std::clamp(vp.primary.filterLevel + bothLevelN + sumN(NoteOnDest::PriFilterLevel), 0.0f, 1.5f);
        const float priMorph0  = std::clamp(vp.primary.morph + latchedPriMorphOff, 0.0f, 1.0f);

        priToneL.reset(); priToneR.reset();
        priToneL.setCutoffNorm(priToneVal);
        priToneR.setCutoffNorm(priToneVal);
        priFilterL.reset(); priFilterR.reset();
        priFilterL.setCube(vp.primary.cube);
        priFilterR.setCube(vp.primary.cube);
        priFilterL.setNoteOnParameters(priFreqVal, priX2Val, priLvlVal, vp.primary.filterReverse);
        priFilterR.setNoteOnParameters(priFreqVal, priX2Val, priLvlVal, vp.primary.filterReverse);
        priFilterL.setMorphRealtime(priMorph0);
        priFilterR.setMorphRealtime(priMorph0);

        const float secToneVal = std::clamp(vp.secondary.tone + bothToneN + sumN(NoteOnDest::SecTone), 0.0f, 1.0f);
        const float secFreqVal = std::clamp(vp.secondary.freq + bothFreqN + sumN(NoteOnDest::SecFilterFreq), 0.0f, 1.0f);
        const float secX2Val   = std::clamp(vp.secondary.transform2 + bothXform2N + sumN(NoteOnDest::SecTransform2), 0.0f, 1.0f);
        const float secLvlVal  = std::clamp(vp.secondary.filterLevel + bothLevelN + sumN(NoteOnDest::SecFilterLevel), 0.0f, 1.5f);
        const float secMorph0  = std::clamp(vp.secondary.morph + latchedSecMorphOff, 0.0f, 1.0f);

        secToneL.reset(); secToneR.reset();
        secToneL.setCutoffNorm(secToneVal);
        secToneR.setCutoffNorm(secToneVal);
        secFilterL.reset(); secFilterR.reset();
        secFilterL.setCube(vp.secondary.cube);
        secFilterR.setCube(vp.secondary.cube);
        secFilterL.setNoteOnParameters(secFreqVal, secX2Val, secLvlVal, vp.secondary.filterReverse);
        secFilterR.setNoteOnParameters(secFreqVal, secX2Val, secLvlVal, vp.secondary.filterReverse);
        secFilterL.setMorphRealtime(secMorph0);
        secFilterR.setMorphRealtime(secMorph0);

        lastPriMorph = std::clamp(vp.primary.morph + latchedPriMorphOff, 0.0f, 1.0f);
        lastSecMorph = std::clamp(vp.secondary.morph + latchedSecMorphOff, 0.0f, 1.0f);

        const float bothAtkN = sumN(NoteOnDest::Attack)  * 99.0f;
        const float bothDecN = sumN(NoteOnDest::Decay)   * 99.0f;
        const float bothRelN = sumN(NoteOnDest::Release) * 99.0f;

        EnvelopeParams priE = vp.primary.ampEnv;
        if (vp.fsAltEnvPri) { priE.sustain = 99.0f; priE.attack = std::min(priE.attack, 12.0f); }
        priE.attack  = std::clamp(priE.attack  + bothAtkN + sumN(NoteOnDest::PriAttack)  * 99.0f, 0.0f, 99.0f);
        priE.decay   = std::clamp(priE.decay   + bothDecN + sumN(NoteOnDest::PriDecay)   * 99.0f, 0.0f, 99.0f);
        priE.release = std::clamp(priE.release + (vp.fsAltRelPri ? 45.0f : 0.0f) + bothRelN + sumN(NoteOnDest::PriRelease) * 99.0f, 0.0f, 99.0f);
        priEnv.noteOn(priE);

        EnvelopeParams secE = vp.secondary.ampEnv;
        if (vp.fsAltEnvSec) { secE.sustain = 99.0f; secE.attack = std::min(secE.attack, 12.0f); }
        secE.attack  = std::clamp(secE.attack  + bothAtkN + sumN(NoteOnDest::SecAttack)  * 99.0f, 0.0f, 99.0f);
        secE.decay   = std::clamp(secE.decay   + bothDecN + sumN(NoteOnDest::SecDecay)   * 99.0f, 0.0f, 99.0f);
        secE.release = std::clamp(secE.release + (vp.fsAltRelSec ? 45.0f : 0.0f) + bothRelN + sumN(NoteOnDest::SecRelease) * 99.0f, 0.0f, 99.0f);
        secEnv.noteOn(secE);

        EnvelopeParams auxE = vp.auxEnv;
        auxE.attack  = std::clamp(auxE.attack  + sumN(NoteOnDest::AuxAttack)  * 99.0f, 0.0f, 99.0f);
        auxE.decay   = std::clamp(auxE.decay   + sumN(NoteOnDest::AuxDecay)   * 99.0f, 0.0f, 99.0f);
        auxE.release = std::clamp(auxE.release + sumN(NoteOnDest::AuxRelease) * 99.0f, 0.0f, 99.0f);
        auxE.amount  = std::clamp(auxE.amount  + latchedAuxAmtN, -1.0f, 1.0f);
        auxEnv.noteOn(auxE);

        for (int i = 0; i < 8; ++i) {
            fg1.setSegment(i, vp.fg1Segs[i]);
            fg2.setSegment(i, vp.fg2Segs[i]);
        }
        fg1.noteOn(midiNote, static_cast<int>(vel01 * 127.0f));
        fg2.noteOn(midiNote, static_cast<int>(vel01 * 127.0f));
    }

    void noteOff(bool holdPri = false, bool holdSec = false) noexcept {
        keyHeld = false;
        if (holdPri) priSustainHeld = true;
        else { priSustainHeld = false; priEnv.noteOff(); }
        if (holdSec) secSustainHeld = true;
        else { secSustainHeld = false; secEnv.noteOff(); }
        if (!priSustainHeld && !secSustainHeld) {
            auxEnv.noteOff();
            fg1.noteOff();
            fg2.noteOff();
        }
    }

    void updateSustainRelease(bool holdPri, bool holdSec) noexcept {
        if (!active || keyHeld) return;
        if (priSustainHeld && !holdPri) { priSustainHeld = false; priEnv.noteOff(); }
        if (secSustainHeld && !holdSec) { secSustainHeld = false; secEnv.noteOff(); }
        if (!priSustainHeld && !secSustainHeld) {
            auxEnv.noteOff();
            fg1.noteOff();
            fg2.noteOff();
        }
    }

    bool isActive() const noexcept { return active; }
    int getNote() const noexcept { return note; }

    float getLastPriMorph() const noexcept { return lastPriMorph; }
    float getLastSecMorph() const noexcept { return lastSecMorph; }
    float getLastPriEnv()   const noexcept { return lastPriEnv; }
    float getLastSecEnv()   const noexcept { return lastSecEnv; }
    float getLastAuxEnv()   const noexcept { return lastAuxEnv; }
    float getLastFg1()      const noexcept { return lastFg1; }
    float getLastFg2()      const noexcept { return lastFg2; }
    int   getLastFg1Seg()   const noexcept { return fg1.getCurrentSegment(); }
    float getLastFg1Phase() const noexcept { return fg1.getSegmentPhase(); }
    bool  isFg1Active()     const noexcept { return fg1.isActive(); }
    int   getLastFg2Seg()   const noexcept { return fg2.getCurrentSegment(); }
    float getLastFg2Phase() const noexcept { return fg2.getSegmentPhase(); }
    bool  isFg2Active()     const noexcept { return fg2.isActive(); }
    int   getPriEnvStage()  const noexcept { return priEnv.getStageIndex(); }
    float getPriEnvProg()   const noexcept { return priEnv.getStageProgress(); }
    int   getSecEnvStage()  const noexcept { return secEnv.getStageIndex(); }
    float getSecEnvProg()   const noexcept { return secEnv.getStageProgress(); }
    int   getAuxEnvStage()  const noexcept { return auxEnv.getStageIndex(); }
    float getAuxEnvProg()   const noexcept { return auxEnv.getStageProgress(); }

    float processSample(const VoiceParams& vp, const GlobalMidiState& midi) noexcept {
        float L = 0.0f, R = 0.0f;
        processSampleStereo(L, R, vp, midi);
        return 0.5f * (L + R);
    }

    void processSampleStereo(float& outL, float& outR, const VoiceParams& vp, const GlobalMidiState& midi) noexcept {
        outL = 0.0f; outR = 0.0f;
        if (!active) return;

        const bool priHas = priOsc.hasSample();
        const bool secHas = secOsc.hasSample();

        const float env1 = priHas ? priEnv.processSample() : 0.0f;
        const float env2 = secHas ? secEnv.processSample() : 0.0f;
        const float aux  = auxEnv.processSample();

        lastPriEnv = env1;
        lastSecEnv = env2;
        lastAuxEnv = aux;

        const bool priAlive = priHas && priEnv.isActive();
        const bool secAlive = secHas && secEnv.isActive();
        if (!priAlive && !secAlive) {
            active = false;
            lastPriEnv = 0.0f;
            lastSecEnv = 0.0f;
            lastAuxEnv = 0.0f;
            return;
        }

        const FGInputs fgIn { lastLfo1, lastLfo2, midi.footsw1, midi.footsw2, midi.footsw3 };
        const float fg1Raw = fg1.isActive() ? fg1.processSample(fgIn) : 0.0f;
        const float fg2Raw = fg2.isActive() ? fg2.processSample(fgIn) : 0.0f;

        if (ctrlCountdown <= 0) {
            const double stepS = static_cast<double>(kCtrlRate);
            ctrlCountdown = kCtrlRate;

            const auto* mm = vp.modMatrix;
            ModSourcesState preLfo;
            preLfo.modWheel = midi.modWheel;
            preLfo.aftertouch = midi.aftertouch;
            preLfo.polyPressure = polyPressure * vp.pressureScale;
            preLfo.pitchWheel = midi.pitchBend;
            preLfo.midiA = midi.midiA;
            preLfo.midiB = midi.midiB;
            preLfo.midiC = midi.midiC;
            preLfo.midiD = midi.midiD;

            // Pre-evaluate FG/Aux scaling (single pass over 10 cords if present)
            if (mm != nullptr) {
                mm->sumAllRealtime(preLfo, rtVals);
            } else {
                rtVals.fill(0.0f);
            }
            const auto rtAt = [&](RealtimeDest d) noexcept { return rtVals[static_cast<size_t>(d)]; };

            const float fg1Scale = std::clamp(1.0f + latchedFg1AmtN + rtAt(RealtimeDest::FG1Amt), -2.0f, 2.0f);
            const float fg2Scale = std::clamp(1.0f + latchedFg2AmtN + rtAt(RealtimeDest::FG2Amt), -2.0f, 2.0f);
            preLfo.fg1 = fg1Raw * fg1Scale;
            preLfo.fg2 = fg2Raw * fg2Scale;
            lastFg1 = preLfo.fg1;
            lastFg2 = preLfo.fg2;
            const float auxAmtScale = std::clamp(1.0f + rtAt(RealtimeDest::AuxAmt), -2.0f, 2.0f);
            preLfo.auxEnv = aux * auxAmtScale;

            // Re-evaluate single pass only if FG/Aux contributed non-zero values
            if (mm != nullptr && (preLfo.fg1 != 0.0f || preLfo.fg2 != 0.0f || preLfo.auxEnv != 0.0f)) {
                mm->sumAllRealtime(preLfo, rtVals);
            }

            const float r1Mod = latchedLfo1RateN + rtAt(RealtimeDest::LFO1Rate);
            const float r2Mod = latchedLfo2RateN + rtAt(RealtimeDest::LFO2Rate);
            LFOParams p1 = vp.lfo1; p1.rateHz = vp.lfo1RateHz;
            LFOParams p2 = vp.lfo2; p2.rateHz = vp.lfo2RateHz;
            p1.amount *= std::clamp(1.0f + latchedLfo1AmtN, -2.0f, 2.0f);
            p2.amount *= std::clamp(1.0f + latchedLfo2AmtN, -2.0f, 2.0f);
            if (mm != nullptr) {
                const float l1a = rtAt(RealtimeDest::LFO1Amt);
                const float l2a = rtAt(RealtimeDest::LFO2Amt);
                if (l1a != 0.0f && mm->hasRealtimeDest(RealtimeDest::LFO1Amt))
                    p1.amount *= std::clamp(l1a, -1.0f, 1.0f);
                if (l2a != 0.0f && mm->hasRealtimeDest(RealtimeDest::LFO2Amt))
                    p2.amount *= std::clamp(l2a, -1.0f, 1.0f);
            }
            lastLfo1 = lfo1Gen.processSample(p1, r1Mod * 12.0f, stepS);
            lastLfo2 = lfo2Gen.processSample(p2, r2Mod * 12.0f, stepS);
            preLfo.lfo1 = lastLfo1;
            preLfo.lfo2 = lastLfo2;

            // Final single pass including LFO1/LFO2
            if (mm != nullptr) {
                mm->sumAllRealtime(preLfo, rtVals);
            }

            // Realtime Attack/Decay/Release modulation (cached inside envelope!)
            const float rtAtkBoth = rtAt(RealtimeDest::Attack)  * 99.0f;
            const float rtDecBoth = rtAt(RealtimeDest::Decay)   * 99.0f;
            const float rtRelBoth = rtAt(RealtimeDest::Release) * 99.0f;
            if (priHas) {
                priEnv.setRealtimeTimeMods(rtAtkBoth + rtAt(RealtimeDest::PriAttack) * 99.0f,
                                           rtDecBoth + rtAt(RealtimeDest::PriDecay)  * 99.0f,
                                           rtRelBoth + rtAt(RealtimeDest::PriRelease)* 99.0f);
            }
            if (secHas) {
                secEnv.setRealtimeTimeMods(rtAtkBoth + rtAt(RealtimeDest::SecAttack) * 99.0f,
                                           rtDecBoth + rtAt(RealtimeDest::SecDecay)  * 99.0f,
                                           rtRelBoth + rtAt(RealtimeDest::SecRelease)* 99.0f);
            }
            auxEnv.setRealtimeTimeMods(rtAt(RealtimeDest::AuxAttack) * 99.0f,
                                       rtAt(RealtimeDest::AuxDecay)  * 99.0f,
                                       rtAt(RealtimeDest::AuxRelease)* 99.0f);

            // Portamento rate realtime scaling (stepped at control rate)
            const float invSrSafe = static_cast<float>(stepS / std::max(8000.0, sr));
            const float portScaleBoth = rtAt(RealtimeDest::PortRate);
            float priPortOff = 0.0f;
            if (priPortDur > 0.0f && priPortElapsed < priPortDur) {
                const float priPortRateScale = std::clamp(1.0f + (portScaleBoth + rtAt(RealtimeDest::PriPortRate)) * 2.0f, 0.1f, 8.0f);
                const float u = priPortElapsed / priPortDur;
                priPortOff = priPortStartOffset * (1.0f - portamentoShapeCurve(u, priPortShape));
                priPortElapsed += invSrSafe / priPortRateScale;
                if (priPortElapsed >= priPortDur) priPortStartOffset = 0.0f;
            }
            float secPortOff = 0.0f;
            if (secPortDur > 0.0f && secPortElapsed < secPortDur) {
                const float secPortRateScale = std::clamp(1.0f + (portScaleBoth + rtAt(RealtimeDest::SecPortRate)) * 2.0f, 0.1f, 8.0f);
                const float u = secPortElapsed / secPortDur;
                secPortOff = secPortStartOffset * (1.0f - portamentoShapeCurve(u, secPortShape));
                secPortElapsed += invSrSafe / secPortRateScale;
                if (secPortElapsed >= secPortDur) secPortStartOffset = 0.0f;
            }

            const float bothPitchR = rtAt(RealtimeDest::Pitch);
            cachedPriPitch = priPortOff + midi.pitchBend * vp.pitchBendRangeSt + latchedPriPitch + (bothPitchR + rtAt(RealtimeDest::PriPitch)) * 12.0f;
            cachedSecPitch = secPortOff + midi.pitchBend * vp.pitchBendRangeSt + latchedSecPitch + (bothPitchR + rtAt(RealtimeDest::SecPitch)) * 12.0f;

            // STRICT HARDWARE RULE: Only Morph is modulated continuously in real time.
            const float bothMorphR  = rtAt(RealtimeDest::Morph);
            const float priMorphEff = std::clamp(vp.primary.morph + latchedPriMorphOff + bothMorphR + rtAt(RealtimeDest::PriMorph), 0.0f, 1.0f);
            const float secMorphEff = std::clamp(vp.secondary.morph + latchedSecMorphOff + bothMorphR + rtAt(RealtimeDest::SecMorph), 0.0f, 1.0f);
            lastPriMorph = priMorphEff;
            lastSecMorph = secMorphEff;

            if (priHas) {
                priFilterL.setCube(vp.primary.cube);
                priFilterR.setCube(vp.primary.cube);
                priFilterL.setDrive(vp.drive);
                priFilterR.setDrive(vp.drive);
                priFilterL.setMorphRealtime(priMorphEff);
                priFilterR.setMorphRealtime(priMorphEff);
            }
            if (secHas) {
                secFilterL.setCube(vp.secondary.cube);
                secFilterR.setCube(vp.secondary.cube);
                secFilterL.setDrive(vp.drive);
                secFilterR.setDrive(vp.drive);
                secFilterL.setMorphRealtime(secMorphEff);
                secFilterR.setMorphRealtime(secMorphEff);
            }

            float mix = std::clamp(vp.layerMix + latchedLayerMixOffset + rtAt(RealtimeDest::LayerMix), 0.0f, 1.0f);
            if (vp.xfadeMode == 1) {
                const float bal = std::clamp(vp.xfadeBal / 127.0f, 0.0f, 1.0f);
                const float amt = std::max(0.01f, vp.xfadeAmt / 255.0f);
                const float mod = latchedXFadeMod + rtAt(RealtimeDest::Crossfade);
                float pos = std::clamp(bal + mod * (0.5f / amt), 0.0f, 1.0f);
                mix = (vp.xfadeDir == 1) ? (1.0f - pos) : pos;
            } else if (vp.xfadeMode == 2) {
                mix = vp.fsXSwitchControlled ? (vp.fsXSwitchActive ? 1.0f : 0.0f) : latchedXSwitchMix;
            } else if (vp.fsXSwitchControlled) {
                mix = vp.fsXSwitchActive ? 1.0f : 0.0f;
            }

            const float ampMod = std::clamp(1.0f + rtAt(RealtimeDest::AmpVolume), 0.0f, 2.0f);
            const float priVolMul = std::clamp(1.0f + latchedPriVolMod + rtAt(RealtimeDest::PriVolume), 0.0f, 2.0f);
            const float secVolMul = std::clamp(1.0f + latchedSecVolMod + rtAt(RealtimeDest::SecVolume), 0.0f, 2.0f);
            const float g1 = (1.0f - mix) * velocity * vp.masterGain * ampMod * priVolMul * priZoneGain;
            const float g2 = mix * velocity * vp.masterGain * ampMod * secVolMul * secZoneGain;

            // Cached equal-power stereo balance per layer (eliminates 4 trig calls/sample/voice!)
            constexpr float kHalfPi = 1.5707963267948966f;
            constexpr float kSqrt2  = 1.4142135623730950f;
            const float bothPanR = rtAt(RealtimeDest::Pan);
            const float a1 = (std::clamp(vp.primary.sample.pan   + priZonePan + latchedPriPanMod + bothPanR + rtAt(RealtimeDest::PriPan), -1.0f, 1.0f) * 0.5f + 0.5f) * kHalfPi;
            const float a2 = (std::clamp(vp.secondary.sample.pan + secZonePan + latchedSecPanMod + bothPanR + rtAt(RealtimeDest::SecPan), -1.0f, 1.0f) * 0.5f + 0.5f) * kHalfPi;
            if (std::abs(a1 - lastA1) > 1.0e-4f) {
                lastA1 = a1;
                panL1 = std::cos(a1) * kSqrt2;
                panR1 = std::sin(a1) * kSqrt2;
            }
            if (std::abs(a2 - lastA2) > 1.0e-4f) {
                lastA2 = a2;
                panL2 = std::cos(a2) * kSqrt2;
                panR2 = std::sin(a2) * kSqrt2;
            }
            cachedG1L = g1 * panL1;
            cachedG1R = g1 * panR1;
            cachedG2L = g2 * panL2;
            cachedG2R = g2 * panR2;
        }
        --ctrlCountdown;

        float accL = 0.0f, accR = 0.0f;
        if (priHas && (cachedG1L != 0.0f || cachedG1R != 0.0f) && env1 > 0.0f) {
            float raw1L = 0.0f, raw1R = 0.0f;
            priOsc.processSampleStereo(raw1L, raw1R, cachedPriPitch);
            if (priDoubleActive) {
                float d1L = 0.0f, d1R = 0.0f;
                priOsc2.processSampleStereo(d1L, d1R, cachedPriPitch);
                raw1L = 0.70710678f * (raw1L + d1L);
                raw1R = 0.70710678f * (raw1R + d1R);
            }
            accL += priFilterL.processSample(priToneL.processSample(raw1L)) * env1 * cachedG1L;
            accR += priFilterR.processSample(priToneR.processSample(raw1R)) * env1 * cachedG1R;
        }

        if (secHas && (cachedG2L != 0.0f || cachedG2R != 0.0f) && env2 > 0.0f) {
            float raw2L = 0.0f, raw2R = 0.0f;
            secOsc.processSampleStereo(raw2L, raw2R, cachedSecPitch);
            if (secDoubleActive) {
                float d2L = 0.0f, d2R = 0.0f;
                secOsc2.processSampleStereo(d2L, d2R, cachedSecPitch);
                raw2L = 0.70710678f * (raw2L + d2L);
                raw2R = 0.70710678f * (raw2R + d2R);
            }
            accL += secFilterL.processSample(secToneL.processSample(raw2L)) * env2 * cachedG2L;
            accR += secFilterR.processSample(secToneR.processSample(raw2R)) * env2 * cachedG2R;
        }

        if (declickSamples < kDeclickLen) {
            const float dc = static_cast<float>(++declickSamples) / static_cast<float>(kDeclickLen);
            accL *= dc;
            accR *= dc;
        }
        outL = accL;
        outR = accR;
    }

private:
    double sr = 44100.0;
    bool active = false;
    int declickSamples = 0;
    static constexpr int kDeclickLen = 24;
    static constexpr int kCtrlRate = 16;
    int ctrlCountdown = 0;
    std::array<float, static_cast<size_t>(RealtimeDest::Count)> rtVals{};
    float cachedPriPitch = 0.0f, cachedSecPitch = 0.0f;
    float lastA1 = -10.0f, lastA2 = -10.0f;
    float panL1 = 1.0f, panR1 = 1.0f, panL2 = 1.0f, panR2 = 1.0f;
    float cachedG1L = 0.0f, cachedG1R = 0.0f, cachedG2L = 0.0f, cachedG2R = 0.0f;
    int note = 60;
    float velocity = 1.0f;
    LFO lfo1Gen, lfo2Gen;
    uint32_t noteCounter = 1;
    float lastLfo1 = 0.0f;
    float lastLfo2 = 0.0f;

    float lastPriMorph = 0.2f;
    float lastSecMorph = 0.35f;
    float lastPriEnv = 0.0f;
    float lastSecEnv = 0.0f;
    float lastAuxEnv = 0.0f;
    float lastFg1 = 0.0f;
    float lastFg2 = 0.0f;

    float latchedPriPitch = 0.0f;
    float latchedSecPitch = 0.0f;
    float latchedLayerMixOffset = 0.0f;
    float latchedXFadeMod = 0.0f;
    float latchedXSwitchMix = 0.0f;
    float latchedPriVolMod = 0.0f, latchedSecVolMod = 0.0f;
    float latchedPriPanMod = 0.0f, latchedSecPanMod = 0.0f;
    float latchedPriMorphOff = 0.0f, latchedSecMorphOff = 0.0f;
    float latchedLfo1AmtN = 0.0f, latchedLfo1RateN = 0.0f;
    float latchedLfo2AmtN = 0.0f, latchedLfo2RateN = 0.0f;
    float latchedFg1AmtN = 0.0f, latchedFg2AmtN = 0.0f, latchedAuxAmtN = 0.0f;
    float polyPressure = 0.0f;
    bool keyHeld = false;
    bool priSustainHeld = false;
    bool secSustainHeld = false;

    float priPortStartOffset = 0.0f, priPortDur = 0.0f, priPortElapsed = 0.0f;
    float secPortStartOffset = 0.0f, secPortDur = 0.0f, secPortElapsed = 0.0f;
    int   priPortShape = 0, secPortShape = 0;

    const MultiSample* priMulti = nullptr;
    const MultiSample* secMulti = nullptr;
    float priZoneGain = 1.0f, priZonePan = 0.0f;
    float secZoneGain = 1.0f, secZonePan = 0.0f;

    SampleOscillator priOsc;
    SampleOscillator priOsc2;
    bool priDoubleActive = false;
    ToneLPFilter priToneL, priToneR;
    ZPlaneFilter priFilterL, priFilterR;
    DAHDSREnvelope priEnv;

    SampleOscillator secOsc;
    SampleOscillator secOsc2;
    bool secDoubleActive = false;
    ToneLPFilter secToneL, secToneR;
    ZPlaneFilter secFilterL, secFilterR;
    DAHDSREnvelope secEnv;

    DAHDSREnvelope auxEnv;
    FunctionGenerator fg1, fg2;
};

} // namespace up94
