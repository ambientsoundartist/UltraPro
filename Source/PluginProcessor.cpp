#include "PluginProcessor.h"
#include "PluginEditor.h"

UltraProteusAudioProcessor::UltraProteusAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParams()) {
    formatManager.registerBasicFormats();
    syncModMatrixFromAPVTS();
    syncFGsFromAPVTS();
}

juce::AudioProcessorValueTreeState::ParameterLayout UltraProteusAudioProcessor::createParams() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Master / Global
    p.push_back(std::make_unique<juce::AudioParameterFloat>("layerMix", "Layer Mix", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("drive", "Filter Drive", 0.25f, 3.0f, 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lfo1Rate", "LFO 1 Rate", 0.05f, 25.0f, 1.6f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lfo2Rate", "LFO 2 Rate", 0.05f, 25.0f, 0.7f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Master Gain", 0.0f, 1.0f, 0.35f));

    // Primary Layer
    p.push_back(std::make_unique<juce::AudioParameterInt>("priCube", "Pri Cube", 0, 288, 22));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priTone", "Pri Tone*", 0.0f, 1.0f, 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priFreq", "Pri Freq*", 0.0f, 1.0f, 0.45f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priMorph", "Pri Morph", 0.0f, 1.0f, 0.20f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priXform2", "Pri Xform2*", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priLevel", "Pri Level*", 0.0f, 1.5f, 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("priReverse", "Pri Reverse", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priA", "Pri Attack", 0.0f, 99.0f, 2.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priH", "Pri Hold", 0.0f, 99.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priD", "Pri Decay", 0.0f, 99.0f, 35.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priS", "Pri Sustain", 0.0f, 99.0f, 85.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("priR", "Pri Release", 0.0f, 99.0f, 28.0f));

    // Secondary Layer
    p.push_back(std::make_unique<juce::AudioParameterInt>("secCube", "Sec Cube", 0, 288, 48));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secTone", "Sec Tone*", 0.0f, 1.0f, 0.85f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secFreq", "Sec Freq*", 0.0f, 1.0f, 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secMorph", "Sec Morph", 0.0f, 1.0f, 0.35f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secXform2", "Sec Xform2*", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secLevel", "Sec Level*", 0.0f, 1.5f, 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("secReverse", "Sec Reverse", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secA", "Sec Attack", 0.0f, 99.0f, 12.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secH", "Sec Hold", 0.0f, 99.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secD", "Sec Decay", 0.0f, 99.0f, 45.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secS", "Sec Sustain", 0.0f, 99.0f, 75.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("secR", "Sec Release", 0.0f, 99.0f, 40.0f));

    // Shared Aux DAHDSR Envelope
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxDelay", "Aux Delay", 0.0f, 127.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxA", "Aux Attack", 0.0f, 99.0f, 20.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxH", "Aux Hold", 0.0f, 99.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxD", "Aux Decay", 0.0f, 99.0f, 50.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxS", "Aux Sustain", 0.0f, 99.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxR", "Aux Release", 0.0f, 99.0f, 30.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("auxAmt", "Aux Amount", -1.0f, 1.0f, 0.0f));

    // Default 10 Note-On PatchCords
    struct DefN { int src; int dst; int amt; };
    const DefN defN[10] = {
        { (int)up94::NoteOnSource::Key,      (int)up94::NoteOnDest::PriFilterFreq,  45 },
        { (int)up94::NoteOnSource::Key,      (int)up94::NoteOnDest::SecFilterFreq,  45 },
        { (int)up94::NoteOnSource::Velocity, (int)up94::NoteOnDest::PriFilterFreq,  26 },
        { (int)up94::NoteOnSource::Velocity, (int)up94::NoteOnDest::SecFilterFreq,  26 },
        { (int)up94::NoteOnSource::ModWheel, (int)up94::NoteOnDest::PriTransform2, 127 },
        { (int)up94::NoteOnSource::ModWheel, (int)up94::NoteOnDest::SecTransform2, 127 },
        { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
    };
    const int maxNS = (int)up94::NoteOnSource::Count - 1;
    const int maxND = (int)up94::NoteOnDest::Count - 1;
    for (int i = 0; i < 10; ++i) {
        const juce::String idx = juce::String(i);
        p.push_back(std::make_unique<juce::AudioParameterInt>("nSrc" + idx, "N" + idx + " Src", 0, maxNS, defN[i].src));
        p.push_back(std::make_unique<juce::AudioParameterInt>("nDst" + idx, "N" + idx + " Dst", 0, maxND, defN[i].dst));
        p.push_back(std::make_unique<juce::AudioParameterInt>("nAmt" + idx, "N" + idx + " Amt", -128, 127, defN[i].amt));
    }

    // Default 10 Realtime PatchCords
    struct DefR { int src; int dst; int amt; };
    const DefR defR[10] = {
        { (int)up94::RealtimeSource::FG1,    (int)up94::RealtimeDest::PriMorph,  85 },
        { (int)up94::RealtimeSource::FG1,    (int)up94::RealtimeDest::SecMorph,  85 },
        { (int)up94::RealtimeSource::LFO1,   (int)up94::RealtimeDest::PriMorph,  20 },
        { (int)up94::RealtimeSource::LFO2,   (int)up94::RealtimeDest::SecMorph,  20 },
        { (int)up94::RealtimeSource::AuxEnv, (int)up94::RealtimeDest::PriMorph,  70 },
        { (int)up94::RealtimeSource::AuxEnv, (int)up94::RealtimeDest::SecMorph,  70 },
        { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
    };
    const int maxRS = (int)up94::RealtimeSource::Count - 1;
    const int maxRD = (int)up94::RealtimeDest::Count - 1;
    for (int i = 0; i < 10; ++i) {
        const juce::String idx = juce::String(i);
        p.push_back(std::make_unique<juce::AudioParameterInt>("rSrc" + idx, "R" + idx + " Src", 0, maxRS, defR[i].src));
        p.push_back(std::make_unique<juce::AudioParameterInt>("rDst" + idx, "R" + idx + " Dst", 0, maxRD, defR[i].dst));
        p.push_back(std::make_unique<juce::AudioParameterInt>("rAmt" + idx, "R" + idx + " Amt", -128, 127, defR[i].amt));
    }

    // Default FG1 (8-seg morph sweep looping while NoteOn held) & FG2 (Velocity-conditional jump demo)
    struct DefFG { int type; int val; int ms; int shape; int cond; int cval; int dest; };
    const DefFG defFG1[8] = {
        { 0,  108, 120,  2, 0,   0, 0 }, // Expo+2 up
        { 0,   19, 400, 12, 0,   0, 0 }, // Squeeze down
        { 0,  120, 350,  8, 2,   0, 1 }, // Circ1.4 up, NoteOnEnd -> Seg 1
        { 0,    0, 600,  3, 0,   0, 0 }, // Expo+3 decay
        { 0,    0, 250,  0, 0,   0, 0 },
        { 0,    0, 250,  0, 0,   0, 0 },
        { 0,    0, 250,  0, 0,   0, 0 },
        { 0,    0, 250,  0, 0,   0, 0 }
    };
    const DefFG defFG2[8] = {
        { 0,   90,  60,  9, 14, -84, 4 }, // VelocityEnd < 84 -> Seg 4
        { 0,   32, 250,  2,  0,   0, 0 },
        { 0,   64, 350, 33,  0,   0, 0 }, // ZizZag1
        { 0,    0, 500,  4,  0,   0, 0 },
        { 1,   40, 180, 12,  0,   0, 0 }, // Delta +40
        { 2,   80, 400, 40,  0,   0, 0 }, // Random + Chaos25
        { 0,    0, 200,  0,  0,   0, 0 },
        { 0,    0, 200,  0,  0,   0, 0 }
    };

    auto addFGParams = [&](const juce::String& pfx, const DefFG defs[8]) {
        for (int s = 0; s < 8; ++s) {
            const juce::String k = pfx + juce::String(s);
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Typ",  k + " Type",  0,   3, defs[s].type));
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Lvl",  k + " Level", -127, 127, defs[s].val));
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Ms",   k + " Time",  0, 4095, defs[s].ms));
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Shp",  k + " Shape", 0,   62, defs[s].shape));
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Cnd",  k + " Cond",  0,   15, defs[s].cond));
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Cvl",  k + " CVal",  -127, 127, defs[s].cval));
            p.push_back(std::make_unique<juce::AudioParameterInt>(k + "Dst",  k + " Dest",  0,    7, defs[s].dest));
        }
    };
    addFGParams("fg1_", defFG1);
    addFGParams("fg2_", defFG2);


    // v0.6.0 Dual Digital FX (A/B) with B->A routing (0..100%, 101 = Only into FX A)
    {
        juce::StringArray fxAChoices, fxBChoices;
        for (int i = 0; i < (int)up94::DualEffects::FXAType::Count; ++i)
            fxAChoices.add(up94::DualEffects::fxAName(i));
        for (int i = 0; i < (int)up94::DualEffects::FXBType::Count; ++i)
            fxBChoices.add(up94::DualEffects::fxBName(i));

        p.push_back(std::make_unique<juce::AudioParameterChoice>("fxAType", "FX A Type",      fxAChoices, 0));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("fxAMix",   "FX A Mix",       0.0f, 1.0f, 0.30f));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("fxAParam", "FX A Time/Rate", 0.0f, 1.0f, 0.45f));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("fxAFb",    "FX A FB/Depth",  0.0f, 0.92f, 0.35f));

        p.push_back(std::make_unique<juce::AudioParameterChoice>("fxBType", "FX B Type",      fxBChoices, 0));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("fxBMix",   "FX B Mix",       0.0f, 1.0f, 0.28f));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("fxBParam", "FX B Rate/Drv",  0.0f, 1.0f, 0.40f));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("fxBFb",    "FX B FB/Depth",  0.0f, 0.92f, 0.30f));

        p.push_back(std::make_unique<juce::AudioParameterInt>("fxBtoA", "FX B->A Routing", 0, 101, 50));
    }


    // v0.7.0 5-Waveform LFO Engine params (keeps existing lfo1Rate / lfo2Rate compatible)
    {
        juce::StringArray lfoShapes;
        for (int i = 0; i < up94::LFO::kNumShapes; ++i)
            lfoShapes.add(up94::LFO::shapeName(i));

        p.push_back(std::make_unique<juce::AudioParameterChoice>("lfo1Shape", "LFO 1 Shape", lfoShapes, 2));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("lfo1Delay",  "LFO 1 Delay (s)", 0.0f, 13.0f, 0.0f));
        p.push_back(std::make_unique<juce::AudioParameterInt>("lfo1Var",      "LFO 1 Variation", 0, 127, 0));
        p.push_back(std::make_unique<juce::AudioParameterInt>("lfo1Amt",      "LFO 1 Amount", -128, 127, 127));

        p.push_back(std::make_unique<juce::AudioParameterChoice>("lfo2Shape", "LFO 2 Shape", lfoShapes, 2));
        p.push_back(std::make_unique<juce::AudioParameterFloat>("lfo2Delay",  "LFO 2 Delay (s)", 0.0f, 13.0f, 0.0f));
        p.push_back(std::make_unique<juce::AudioParameterInt>("lfo2Var",      "LFO 2 Variation", 0, 127, 0));
        p.push_back(std::make_unique<juce::AudioParameterInt>("lfo2Amt",      "LFO 2 Amount", -128, 127, 127));
    }


    // v0.8.0 Per-Layer Sample Controls (Start*, Loop, Reverse, Pan, Transpose)
    {
        auto addSmp = [&](const juce::String& pfx) {
            p.push_back(std::make_unique<juce::AudioParameterFloat>(pfx + "Start",  pfx + " Start*",    0.0f,  0.99f, 0.0f));
            p.push_back(std::make_unique<juce::AudioParameterBool> (pfx + "Loop",   pfx + " Loop",      true));
            p.push_back(std::make_unique<juce::AudioParameterBool> (pfx + "SmpRev", pfx + " Reverse",   false));
            p.push_back(std::make_unique<juce::AudioParameterFloat>(pfx + "Pan",    pfx + " Pan",      -1.0f,  1.0f,  0.0f));
            p.push_back(std::make_unique<juce::AudioParameterInt>  (pfx + "Trans",    pfx + " Transpose",     -24,   24,    0));
            // v0.9.5 UltraProteus menu additions
            p.push_back(std::make_unique<juce::AudioParameterBool> (pfx + "NonTrans", pfx + " Nontranspose",   false));
            p.push_back(std::make_unique<juce::AudioParameterInt>  (pfx + "Coarse",   pfx + " Coarse Tune",   -36,   36,    0));
            p.push_back(std::make_unique<juce::AudioParameterInt>  (pfx + "Fine",     pfx + " Fine Tune",     -64,   64,    0));
            p.push_back(std::make_unique<juce::AudioParameterInt>  (pfx + "DblDet",   pfx + " Double+Detune",   0,   15,    0));
        };
        addSmp("pri");
        addSmp("sec");
    }

    // v0.9.6 Voice tab: Portamento (Rate Off..127, Shape Lin/Ex1..Ex8, Mode Mono..Poly 5)
    {
        juce::StringArray portShapes { "Lin", "Ex1", "Ex2", "Ex3", "Ex4", "Ex5", "Ex6", "Ex7", "Ex8" };
        juce::StringArray portModes  { "Mono (1 key)", "Poly 2 keys", "Poly 3 keys", "Poly 4 keys", "Poly 5 keys" };
        p.push_back(std::make_unique<juce::AudioParameterInt>   ("priPortRate",  "Pri Portamento Rate",  0, 127, 0));
        p.push_back(std::make_unique<juce::AudioParameterInt>   ("secPortRate",  "Sec Portamento Rate",  0, 127, 0));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("priPortShape", "Pri Portamento Shape", portShapes, 0));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("secPortShape", "Sec Portamento Shape", portShapes, 0));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("portMode",     "Portamento Mode",      portModes,  0));

        // v0.9.7 Crossfade / Cross-Switch (Preset Menu pp. 111-113)
        juce::StringArray xfModes { "Off", "X-Fade", "X-Switch" };
        juce::StringArray xfDirs  { "Pri -> Sec", "Sec -> Pri" };
        p.push_back(std::make_unique<juce::AudioParameterChoice>("xfadeMode", "Crossfade Mode",      xfModes, 0));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("xfadeDir",  "Crossfade Direction", xfDirs,  0));
        p.push_back(std::make_unique<juce::AudioParameterInt>   ("xfadeBal",  "Crossfade Balance",   0, 127,  64));
        p.push_back(std::make_unique<juce::AudioParameterInt>   ("xfadeAmt",  "Crossfade Amount",    0, 255, 128));
        p.push_back(std::make_unique<juce::AudioParameterInt>   ("xswPoint",  "Cross-Switch Point",  0, 127,  64));

        // v0.9.12 Controllers & Expression (Preset Menu)
        p.push_back(std::make_unique<juce::AudioParameterInt>("pbRange",  "Pitch Bend Range", -1, 12, 2)); // -1 = Global (+/-2 st)
        p.push_back(std::make_unique<juce::AudioParameterInt>("pressAmt", "Pressure Amount",  -128, 127, 127));
        p.push_back(std::make_unique<juce::AudioParameterInt>("midiAAmt", "MIDI A Amount",    -128, 127, 127));
        p.push_back(std::make_unique<juce::AudioParameterInt>("midiBAmt", "MIDI B Amount",    -128, 127, 127));
        p.push_back(std::make_unique<juce::AudioParameterInt>("midiCAmt", "MIDI C Amount",    -128, 127, 127));
        p.push_back(std::make_unique<juce::AudioParameterInt>("midiDAmt", "MIDI D Amount",    -128, 127, 127));
        juce::StringArray fsDests {
            "Off",
            "Sustain (Both)", "Sustain (Pri)", "Sustain (Sec)",
            "Alt Vol Env (Both)", "Alt Vol Env (Pri)", "Alt Vol Env (Sec)",
            "Alt Vol Rel (Both)", "Alt Vol Rel (Pri)", "Alt Vol Rel (Sec)",
            "Cross-Switch",
            "Portamento (Both)", "Portamento (Pri)", "Portamento (Sec)"
        };
        p.push_back(std::make_unique<juce::AudioParameterChoice>("fs1Dest", "Footswitch 1 Dest", fsDests, 1));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("fs2Dest", "Footswitch 2 Dest", fsDests, 0));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("fs3Dest", "Footswitch 3 Dest", fsDests, 0));
        juce::StringArray velCurves { "Off", "Global", "Curve 1", "Curve 2", "Curve 3", "Curve 4" };
        p.push_back(std::make_unique<juce::AudioParameterChoice>("velCurve", "Velocity Curve", velCurves, 0));
    }

    return { p.begin(), p.end() };
}

void UltraProteusAudioProcessor::syncModMatrixFromAPVTS() {
    for (int i = 0; i < 10; ++i) {
        const juce::String idx = juce::String(i);
        modMatrix.noteOnCords[i].source = static_cast<up94::NoteOnSource>(static_cast<int>(apvts.getRawParameterValue("nSrc" + idx)->load()));
        modMatrix.noteOnCords[i].dest   = static_cast<up94::NoteOnDest>(static_cast<int>(apvts.getRawParameterValue("nDst" + idx)->load()));
        modMatrix.noteOnCords[i].amount = apvts.getRawParameterValue("nAmt" + idx)->load();

        modMatrix.realtimeCords[i].source = static_cast<up94::RealtimeSource>(static_cast<int>(apvts.getRawParameterValue("rSrc" + idx)->load()));
        modMatrix.realtimeCords[i].dest   = static_cast<up94::RealtimeDest>(static_cast<int>(apvts.getRawParameterValue("rDst" + idx)->load()));
        modMatrix.realtimeCords[i].amount = apvts.getRawParameterValue("rAmt" + idx)->load();
    }
}

void UltraProteusAudioProcessor::syncFGsFromAPVTS() {
    auto loadFG = [&](const juce::String& pfx, std::array<up94::FGSegment, 8>& dst) {
        for (int s = 0; s < 8; ++s) {
            const juce::String k = pfx + juce::String(s);
            dst[s].levelType  = static_cast<up94::FGLevelType>(static_cast<int>(apvts.getRawParameterValue(k + "Typ")->load()));
            dst[s].levelValue = static_cast<int>(apvts.getRawParameterValue(k + "Lvl")->load());
            dst[s].timeMs     = apvts.getRawParameterValue(k + "Ms")->load();
            dst[s].shape      = static_cast<int>(apvts.getRawParameterValue(k + "Shp")->load());
            dst[s].condJump   = static_cast<up94::FGCondJump>(static_cast<int>(apvts.getRawParameterValue(k + "Cnd")->load()));
            dst[s].condValue  = static_cast<int>(apvts.getRawParameterValue(k + "Cvl")->load());
            dst[s].destSeg    = static_cast<int>(apvts.getRawParameterValue(k + "Dst")->load());
        }
    };
    loadFG("fg1_", fg1Segs);
    loadFG("fg2_", fg2Segs);
}

void UltraProteusAudioProcessor::prepareToPlay(double sampleRate, int) {
    telemetry.sampleRate.store(sampleRate > 0.0 ? sampleRate : 44100.0, std::memory_order_relaxed);
    dualFX.prepare(sampleRate);
    for (auto& v : voices) {
        v.prepare(sampleRate);
    }
}

bool UltraProteusAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

namespace {
inline uint32_t readU32LE(const uint8_t* p) noexcept {
    return static_cast<uint32_t>(p[0])
         | (static_cast<uint32_t>(p[1]) << 8)
         | (static_cast<uint32_t>(p[2]) << 16)
         | (static_cast<uint32_t>(p[3]) << 24);
}

void parseWavSmplChunk(const juce::File& wavFile, size_t numSamples,
                       up94::SampleLoopInfo& outLoop, double& outRootNote) {
    outLoop = {};
    outRootNote = 60.0;
    std::unique_ptr<juce::FileInputStream> in(wavFile.createInputStream());
    if (in == nullptr || !in->openedOk()) return;

    uint8_t riff[12]{};
    if (in->read(riff, 12) != 12) return;
    const bool isRiff = (riff[0] == 'R' && riff[1] == 'I' && riff[2] == 'F' && riff[3] == 'F');
    const bool isRf64 = (riff[0] == 'R' && riff[1] == 'F' && riff[2] == '6' && riff[3] == '4');
    const bool isWave = (riff[8] == 'W' && riff[9] == 'A' && riff[10] == 'V' && riff[11] == 'E');
    if ((!isRiff && !isRf64) || !isWave) return;

    const juce::int64 fileSize = in->getTotalLength();
    while (in->getPosition() + 8 <= fileSize) {
        uint8_t hdr[8]{};
        if (in->read(hdr, 8) != 8) break;
        const uint32_t chunkSize = readU32LE(hdr + 4);
        const juce::int64 chunkStart = in->getPosition();

        if (hdr[0] == 's' && hdr[1] == 'm' && hdr[2] == 'p' && hdr[3] == 'l' && chunkSize >= 36) {
            uint8_t smplHdr[36]{};
            if (in->read(smplHdr, 36) == 36) {
                const uint32_t midiUnity = readU32LE(smplHdr + 12);
                if (midiUnity > 0 && midiUnity <= 127)
                    outRootNote = static_cast<double>(midiUnity);

                const uint32_t numLoops = readU32LE(smplHdr + 28);
                if (numLoops > 0 && chunkSize >= 60) {
                    uint8_t loopBytes[24]{};
                    if (in->read(loopBytes, 24) == 24) {
                        const uint32_t loopType = readU32LE(loopBytes + 4);
                        const uint32_t loopStart = readU32LE(loopBytes + 8);
                        const uint32_t loopEndIncl = readU32LE(loopBytes + 12);
                        const size_t le = std::min(static_cast<size_t>(loopEndIncl) + 1, numSamples);
                        if (loopStart < le && (le - loopStart) >= 2) {
                            outLoop.hasLoop = true;
                            outLoop.loopStart = static_cast<size_t>(loopStart);
                            outLoop.loopEnd = le;
                            outLoop.loopType = static_cast<int>(loopType <= 2 ? loopType : 0);
                        }
                    }
                }
            }
            return;
        }

        const juce::int64 skipTo = chunkStart + static_cast<juce::int64>(chunkSize) + (chunkSize & 1u);
        if (skipTo <= chunkStart || skipTo > fileSize) break;
        in->setPosition(skipTo);
    }
}
} // namespace

bool UltraProteusAudioProcessor::readWavFile(const juce::File& wavFile, std::vector<float>& destL,
                                             std::vector<float>& destR, double& outSampleRate,
                                             up94::SampleLoopInfo& outLoop, double& outRootNote) {
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(wavFile));
    if (reader == nullptr) return false;
    const int numSamples = static_cast<int>(reader->lengthInSamples);
    const bool isStereo = (reader->numChannels >= 2);
    juce::AudioBuffer<float> tmp(isStereo ? 2 : 1, numSamples);
    reader->read(&tmp, 0, numSamples, 0, true, isStereo);
    destL.assign(tmp.getReadPointer(0), tmp.getReadPointer(0) + numSamples);
    if (isStereo)
        destR.assign(tmp.getReadPointer(1), tmp.getReadPointer(1) + numSamples);
    else
        destR.clear();
    outSampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    parseWavSmplChunk(wavFile, destL.size(), outLoop, outRootNote);
    return true;
}

bool UltraProteusAudioProcessor::readSfzFile(const juce::File& sfzFile, up94::MultiSample& outMs,
                                             up94::SampleLoopInfo& firstLoop) {
    if (!sfzFile.existsAsFile()) return false;
    const std::string text = sfzFile.loadFileAsString().toStdString();
    const auto specs = up94::MultiSample::parseSfzText(text);
    if (specs.empty()) return false;

    const juce::File baseDir = sfzFile.getParentDirectory();
    struct CachedWav {
        std::vector<float> L, R;
        double sr = 44100.0;
        double root = 60.0;
        up94::SampleLoopInfo loop{};
    };
    std::vector<std::pair<juce::String, CachedWav>> cache;
    auto loadCached = [&](const juce::File& f) -> const CachedWav* {
        const juce::String key = f.getFullPathName();
        for (const auto& kv : cache) if (kv.first == key) return &kv.second;
        CachedWav cw;
        if (!readWavFile(f, cw.L, cw.R, cw.sr, cw.loop, cw.root)) return nullptr;
        cache.emplace_back(key, std::move(cw));
        return &cache.back().second;
    };

    outMs.clear();
    firstLoop = {};
    bool gotLoop = false;
    for (const auto& r : specs) {
        juce::File wf(juce::String(r.samplePath));
        if (!wf.existsAsFile())
            wf = baseDir.getChildFile(juce::String(r.samplePath));
        if (!wf.existsAsFile()) continue;
        const CachedWav* cw = loadCached(wf);
        if (cw == nullptr) continue;

        up94::SampleZone z;
        z.dataL = cw->L;
        z.dataR = cw->R;
        z.sampleRate = cw->sr;
        z.rootMidiNote = (r.pitchKeyCenter >= 0) ? static_cast<double>(r.pitchKeyCenter) : cw->root;
        z.loKey = std::min(r.loKey, r.hiKey);
        z.hiKey = std::max(r.loKey, r.hiKey);
        z.loVel = std::min(r.loVel, r.hiVel);
        z.hiVel = std::max(r.loVel, r.hiVel);
        z.tuneCents = r.tuneCents + r.transposeSt * 100.0f;
        z.gainLinear = std::pow(10.0f, r.volumeDb / 20.0f);
        z.panOffset = std::clamp(r.panPct / 100.0f, -1.0f, 1.0f);
        z.hasExplicitLoopMode = r.hasLoopMode;
        z.loopEnabledOverride = r.loopEnabled;
        z.loop = cw->loop;
        if (r.hasLoopStart && r.hasLoopEnd && r.loopEndIncl > r.loopStart) {
            const size_t le = std::min(r.loopEndIncl + 1, z.dataL.size());
            if (r.loopStart < le && (le - r.loopStart) >= 2) {
                z.loop.hasLoop = true;
                z.loop.loopStart = r.loopStart;
                z.loop.loopEnd = le;
                z.loop.loopType = 0;
            }
        }
        if (r.hasLoopMode && !r.loopEnabled)
            z.loop.hasLoop = false;
        z.name = wf.getFileName().toStdString();
        if (!gotLoop && z.loop.hasLoop) { firstLoop = z.loop; gotLoop = true; }
        outMs.addZone(std::move(z));
    }
    return !outMs.isEmpty();
}

void UltraProteusAudioProcessor::loadPrimarySample(const juce::File& file) {
    // Perform all file I/O, decoding, and pitch detection off the audio lock.
    up94::MultiSample loaded;
    up94::SampleLoopInfo lp{};
    double newRate = primarySampleRate;
    double newRoot = primarySampleRoot;
    juce::String newName;
    juce::String newPath = file.getFullPathName();
    std::vector<up94::ExbPresetInfo> newExbPresets;
    int newExbIdx = primaryExbPresetIndex;
    bool isExb = false;

    if (file.hasFileExtension(".exb")) {
        isExb = true;
        const auto exbPath = newPath.toStdString();
        newExbPresets = up94::scanExbPresets(exbPath);
        if (newExbPresets.empty()) {
            const juce::ScopedLock sl(sampleLock);
            primaryLoadError = "No valid E5P1 presets found in .exb";
            return;
        }
        bool validIdx = false;
        for (const auto& info : newExbPresets)
            if (info.index == newExbIdx) { validIdx = true; break; }
        if (!validIdx) newExbIdx = newExbPresets[0].index;

        std::string pName, err;
        if (!up94::loadExbPreset(exbPath, newExbIdx, primaryAutoRemap, loaded, lp, pName, err)) {
            const juce::ScopedLock sl(sampleLock);
            for (auto& v : voices) v.setPrimaryMultiSample(nullptr);
            primaryMulti.clear();
            primarySampleName = "(no matching EBLs)";
            primarySampleLoop = {};
            primaryExbPresets = std::move(newExbPresets);
            primaryExbPresetIndex = newExbIdx;
            primarySamplePath = newPath;
            primaryLoadError = juce::String(err);
            return;
        }
        newName = juce::String(pName) + " (" + juce::String(static_cast<int>(loaded.size())) + "z)";
    } else if (file.hasFileExtension(".sfz")) {
        if (!readSfzFile(file, loaded, lp)) return;
        newName = file.getFileName() + " (" + juce::String(static_cast<int>(loaded.size())) + "z)";
    } else {
        up94::SampleZone z;
        if (!readWavFile(file, z.dataL, z.dataR, z.sampleRate, z.loop, z.rootMidiNote)) return;
        newRate = z.sampleRate;
        newRoot = z.rootMidiNote;
        lp = z.loop;
        z.name = file.getFileName().toStdString();
        loaded.setSingleZone(std::move(z));
        newName = file.getFileName();
    }

    // Hold sampleLock only for the ultra-fast detach + pointer swap.
    {
        const juce::ScopedLock sl(sampleLock);
        for (auto& v : voices) v.setPrimaryMultiSample(nullptr);
        primaryMulti = std::move(loaded);
        primarySampleRate = newRate;
        primarySampleRoot = newRoot;
        primarySampleLoop = lp;
        primarySampleName = newName;
        primarySamplePath = newPath;
        primaryLoadError.clear();
        if (isExb) {
            primaryExbPresets = std::move(newExbPresets);
            primaryExbPresetIndex = newExbIdx;
        } else {
            primaryExbPresets.clear();
            primaryExbPresetIndex = 0;
        }
        for (auto& v : voices) v.setPrimaryMultiSample(&primaryMulti);
    }
}

void UltraProteusAudioProcessor::loadSecondarySample(const juce::File& file) {
    up94::MultiSample loaded;
    up94::SampleLoopInfo lp{};
    double newRate = secondarySampleRate;
    double newRoot = secondarySampleRoot;
    juce::String newName;
    juce::String newPath = file.getFullPathName();
    std::vector<up94::ExbPresetInfo> newExbPresets;
    int newExbIdx = secondaryExbPresetIndex;
    bool isExb = false;

    if (file.hasFileExtension(".exb")) {
        isExb = true;
        const auto exbPath = newPath.toStdString();
        newExbPresets = up94::scanExbPresets(exbPath);
        if (newExbPresets.empty()) {
            const juce::ScopedLock sl(sampleLock);
            secondaryLoadError = "No valid E5P1 presets found in .exb";
            return;
        }
        bool validIdx = false;
        for (const auto& info : newExbPresets)
            if (info.index == newExbIdx) { validIdx = true; break; }
        if (!validIdx) newExbIdx = newExbPresets[0].index;

        std::string pName, err;
        if (!up94::loadExbPreset(exbPath, newExbIdx, secondaryAutoRemap, loaded, lp, pName, err)) {
            const juce::ScopedLock sl(sampleLock);
            for (auto& v : voices) v.setSecondaryMultiSample(nullptr);
            secondaryMulti.clear();
            secondarySampleName = "(no matching EBLs)";
            secondarySampleLoop = {};
            secondaryExbPresets = std::move(newExbPresets);
            secondaryExbPresetIndex = newExbIdx;
            secondarySamplePath = newPath;
            secondaryLoadError = juce::String(err);
            return;
        }
        newName = juce::String(pName) + " (" + juce::String(static_cast<int>(loaded.size())) + "z)";
    } else if (file.hasFileExtension(".sfz")) {
        if (!readSfzFile(file, loaded, lp)) return;
        newName = file.getFileName() + " (" + juce::String(static_cast<int>(loaded.size())) + "z)";
    } else {
        up94::SampleZone z;
        if (!readWavFile(file, z.dataL, z.dataR, z.sampleRate, z.loop, z.rootMidiNote)) return;
        newRate = z.sampleRate;
        newRoot = z.rootMidiNote;
        lp = z.loop;
        z.name = file.getFileName().toStdString();
        loaded.setSingleZone(std::move(z));
        newName = file.getFileName();
    }

    {
        const juce::ScopedLock sl(sampleLock);
        for (auto& v : voices) v.setSecondaryMultiSample(nullptr);
        secondaryMulti = std::move(loaded);
        secondarySampleRate = newRate;
        secondarySampleRoot = newRoot;
        secondarySampleLoop = lp;
        secondarySampleName = newName;
        secondarySamplePath = newPath;
        secondaryLoadError.clear();
        if (isExb) {
            secondaryExbPresets = std::move(newExbPresets);
            secondaryExbPresetIndex = newExbIdx;
        } else {
            secondaryExbPresets.clear();
            secondaryExbPresetIndex = 0;
        }
        for (auto& v : voices) v.setSecondaryMultiSample(&secondaryMulti);
    }
}

void UltraProteusAudioProcessor::setPrimaryExbPreset(int presetIndex) {
    primaryExbPresetIndex = presetIndex;
    if (primarySamplePath.isNotEmpty() && juce::File(primarySamplePath).hasFileExtension(".exb"))
        loadPrimarySample(juce::File(primarySamplePath));
}

void UltraProteusAudioProcessor::setSecondaryExbPreset(int presetIndex) {
    secondaryExbPresetIndex = presetIndex;
    if (secondarySamplePath.isNotEmpty() && juce::File(secondarySamplePath).hasFileExtension(".exb"))
        loadSecondarySample(juce::File(secondarySamplePath));
}

void UltraProteusAudioProcessor::setPrimaryAutoRemap(bool enabled) {
    if (primaryAutoRemap == enabled) return;
    primaryAutoRemap = enabled;
    if (primarySamplePath.isNotEmpty() && juce::File(primarySamplePath).hasFileExtension(".exb"))
        loadPrimarySample(juce::File(primarySamplePath));
}

void UltraProteusAudioProcessor::setSecondaryAutoRemap(bool enabled) {
    if (secondaryAutoRemap == enabled) return;
    secondaryAutoRemap = enabled;
    if (secondarySamplePath.isNotEmpty() && juce::File(secondarySamplePath).hasFileExtension(".exb"))
        loadSecondarySample(juce::File(secondarySamplePath));
}

void UltraProteusAudioProcessor::clearPrimarySample() {
    const juce::ScopedLock sl(sampleLock);
    for (auto& v : voices) v.setPrimaryMultiSample(nullptr);
    primaryMulti.clear();
    primarySampleName = "(empty)"; primarySampleLoop = {}; primarySampleRoot = 60.0;
    primarySamplePath.clear();
    primaryLoadError.clear();
    primaryExbPresets.clear();
    primaryExbPresetIndex = 0;
}

void UltraProteusAudioProcessor::clearSecondarySample() {
    const juce::ScopedLock sl(sampleLock);
    for (auto& v : voices) v.setSecondaryMultiSample(nullptr);
    secondaryMulti.clear();
    secondarySampleName = "(empty)"; secondarySampleLoop = {}; secondarySampleRoot = 60.0;
    secondarySamplePath.clear();
    secondaryLoadError.clear();
    secondaryExbPresets.clear();
    secondaryExbPresetIndex = 0;
}

void UltraProteusAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const juce::ScopedTryLock sampleTryLock(sampleLock);
    if (!sampleTryLock.isLocked())
        return;

    syncModMatrixFromAPVTS();
    syncFGsFromAPVTS();

    auto loadF = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };

    up94::VoiceParams vp;
    vp.layerMix   = loadF("layerMix");
    vp.xfadeMode  = static_cast<int>(loadF("xfadeMode"));
    vp.xfadeDir   = static_cast<int>(loadF("xfadeDir"));
    vp.xfadeBal   = loadF("xfadeBal");
    vp.xfadeAmt   = loadF("xfadeAmt");
    vp.xswPoint   = loadF("xswPoint");
    vp.drive      = loadF("drive");
    vp.lfo1RateHz = loadF("lfo1Rate");
    vp.lfo2RateHz = loadF("lfo2Rate");
    vp.lfo1 = { static_cast<int>(loadF("lfo1Shape")), vp.lfo1RateHz, loadF("lfo1Delay"), loadF("lfo1Var"), loadF("lfo1Amt") };
    vp.lfo2 = { static_cast<int>(loadF("lfo2Shape")), vp.lfo2RateHz, loadF("lfo2Delay"), loadF("lfo2Var"), loadF("lfo2Amt") };
    vp.masterGain = loadF("gain");
    vp.modMatrix  = &modMatrix;
    vp.fg1Segs    = fg1Segs;
    vp.fg2Segs    = fg2Segs;

    vp.primary.cubeIndex     = static_cast<int>(loadF("priCube"));
    vp.primary.cube          = cubeLibrary.getCube(vp.primary.cubeIndex);
    vp.primary.tone          = loadF("priTone");
    vp.primary.freq          = loadF("priFreq");
    vp.primary.morph         = loadF("priMorph");
    vp.primary.transform2    = loadF("priXform2");
    vp.primary.filterLevel   = loadF("priLevel");
    vp.primary.filterReverse = loadF("priReverse") > 0.5f;
    vp.primary.ampEnv        = { 0.0f, loadF("priA"), loadF("priH"), loadF("priD"), loadF("priS"), loadF("priR"), 1.0f };
    vp.primary.sample        = { loadF("priStart"), loadF("priLoop") > 0.5f, loadF("priSmpRev") > 0.5f, loadF("priTrans"), loadF("priPan"),
                                 loadF("priNonTrans") > 0.5f, loadF("priCoarse"), loadF("priFine"), static_cast<int>(loadF("priDblDet")) };
    vp.primary.portRate      = static_cast<int>(loadF("priPortRate"));
    vp.primary.portShape     = static_cast<int>(loadF("priPortShape"));

    vp.secondary.cubeIndex     = static_cast<int>(loadF("secCube"));
    vp.secondary.cube          = cubeLibrary.getCube(vp.secondary.cubeIndex);
    vp.secondary.tone          = loadF("secTone");
    vp.secondary.freq          = loadF("secFreq");
    vp.secondary.morph         = loadF("secMorph");
    vp.secondary.transform2    = loadF("secXform2");
    vp.secondary.filterLevel   = loadF("secLevel");
    vp.secondary.filterReverse = loadF("secReverse") > 0.5f;
    vp.secondary.ampEnv        = { 0.0f, loadF("secA"), loadF("secH"), loadF("secD"), loadF("secS"), loadF("secR"), 1.0f };
    vp.secondary.sample        = { loadF("secStart"), loadF("secLoop") > 0.5f, loadF("secSmpRev") > 0.5f, loadF("secTrans"), loadF("secPan"),
                                 loadF("secNonTrans") > 0.5f, loadF("secCoarse"), loadF("secFine"), static_cast<int>(loadF("secDblDet")) };
    vp.secondary.portRate      = static_cast<int>(loadF("secPortRate"));
    vp.secondary.portShape     = static_cast<int>(loadF("secPortShape"));

    vp.auxEnv = { loadF("auxDelay"), loadF("auxA"), loadF("auxH"), loadF("auxD"), loadF("auxS"), loadF("auxR"), loadF("auxAmt") };

    // v0.9.12 Controllers & Expression scaling + Footswitch Control routing
    const int pbRaw = static_cast<int>(loadF("pbRange"));
    vp.pitchBendRangeSt = (pbRaw < 0) ? 2.0f : static_cast<float>(pbRaw);
    const float pressScale = loadF("pressAmt") / 127.0f;
    vp.pressureScale = pressScale;
    const float mAScale = loadF("midiAAmt") / 127.0f;
    const float mBScale = loadF("midiBAmt") / 127.0f;
    const float mCScale = loadF("midiCAmt") / 127.0f;
    const float mDScale = loadF("midiDAmt") / 127.0f;
    const int velCurveIdx = static_cast<int>(loadF("velCurve"));
    const int fsDests[3] = {
        static_cast<int>(loadF("fs1Dest")),
        static_cast<int>(loadF("fs2Dest")),
        static_cast<int>(loadF("fs3Dest"))
    };

    auto evalFootswitches = [&]() {
        const bool fsOn[3] = { midiState.footsw1, midiState.footsw2, midiState.footsw3 };
        vp.fsSustainPri = vp.fsSustainSec = false;
        vp.fsAltEnvPri  = vp.fsAltEnvSec  = false;
        vp.fsAltRelPri  = vp.fsAltRelSec  = false;
        vp.fsXSwitchActive = false;
        vp.fsXSwitchControlled = false;
        vp.fsPortGatePri = vp.fsPortGateSec = false;
        bool portOnPri = false, portOnSec = false;
        for (int i = 0; i < 3; ++i) {
            const int d = fsDests[i];
            const bool on = fsOn[i];
            if (d == 1)      { vp.fsSustainPri |= on; vp.fsSustainSec |= on; }
            else if (d == 2) { vp.fsSustainPri |= on; }
            else if (d == 3) { vp.fsSustainSec |= on; }
            else if (d == 4) { vp.fsAltEnvPri  |= on; vp.fsAltEnvSec  |= on; }
            else if (d == 5) { vp.fsAltEnvPri  |= on; }
            else if (d == 6) { vp.fsAltEnvSec  |= on; }
            else if (d == 7) { vp.fsAltRelPri  |= on; vp.fsAltRelSec  |= on; }
            else if (d == 8) { vp.fsAltRelPri  |= on; }
            else if (d == 9) { vp.fsAltRelSec  |= on; }
            else if (d == 10){ vp.fsXSwitchControlled = true; vp.fsXSwitchActive |= on; }
            else if (d == 11){ vp.fsPortGatePri = vp.fsPortGateSec = true; portOnPri |= on; portOnSec |= on; }
            else if (d == 12){ vp.fsPortGatePri = true; portOnPri |= on; }
            else if (d == 13){ vp.fsPortGateSec = true; portOnSec |= on; }
        }
        vp.fsPortAllowPri = vp.fsPortGatePri ? portOnPri : true;
        vp.fsPortAllowSec = vp.fsPortGateSec ? portOnSec : true;
    };

    auto makeScaledMidi = [&]() {
        up94::GlobalMidiState sm = midiState;
        sm.aftertouch = midiState.aftertouch * pressScale;
        sm.midiA = midiState.midiA * mAScale;
        sm.midiB = midiState.midiB * mBScale;
        sm.midiC = midiState.midiC * mCScale;
        sm.midiD = midiState.midiD * mDScale;
        return sm;
    };

    evalFootswitches();
    const int portMaxKeys = static_cast<int>(loadF("portMode")) + 1; // 1 = Mono .. 5 = Poly 5 keys

    for (const auto meta : midiMessages) {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) {
            if (heldKeysCount == 0 && chordNoteIdx > 0) {
                prevChordNotes = currChordNotes;
                currChordNotes.fill(-1);
                chordNoteIdx = 0;
            }
            int portFrom = -1;
            if (portMaxKeys == 1) {
                portFrom = lastMonoNote;
            } else if (chordNoteIdx < portMaxKeys && prevChordNotes[chordNoteIdx] >= 0) {
                portFrom = prevChordNotes[chordNoteIdx];
            }
            if (chordNoteIdx < 5)
                currChordNotes[chordNoteIdx] = m.getNoteNumber();
            chordNoteIdx++;
            heldKeysCount++;
            lastMonoNote = m.getNoteNumber();

            const float curvedVel = up94::applyVelocityCurve(m.getFloatVelocity(), velCurveIdx);
            auto& v = voices[nextVoiceIndex];
            nextVoiceIndex = (nextVoiceIndex + 1) % kMaxVoices;
            v.noteOn(m.getNoteNumber(), curvedVel, vp, makeScaledMidi(), portFrom);
        } else if (m.isNoteOff()) {
            if (heldKeysCount > 0) heldKeysCount--;
            for (auto& v : voices) {
                if (v.isActive() && v.getNote() == m.getNoteNumber())
                    v.noteOff(vp.fsSustainPri, vp.fsSustainSec);
            }
        } else if (m.isController()) {
            const int cc = m.getControllerNumber();
            const int raw = m.getControllerValue();
            const float val = raw / 127.0f;
            if (cc == 1)      { midiState.modWheel = val; midiState.midiA = val; }
            else if (cc == 2) midiState.midiB = val;
            else if (cc == 3) midiState.midiC = val;
            else if (cc == 4) midiState.midiD = val;
            else if (cc == 64 || cc == 65 || cc == 66) {
                if (cc == 64) midiState.footsw1 = raw >= 64;
                if (cc == 65) midiState.footsw2 = raw >= 64;
                if (cc == 66) midiState.footsw3 = raw >= 64;
                evalFootswitches();
                for (auto& v : voices)
                    v.updateSustainRelease(vp.fsSustainPri, vp.fsSustainSec);
            }
        } else if (m.isAftertouch()) {
            const int targetNote = m.getNoteNumber();
            const float pp = m.getAfterTouchValue() / 127.0f;
            for (auto& v : voices) {
                if (v.isActive() && v.getNote() == targetNote) v.setPolyPressure(pp);
            }
        } else if (m.isChannelPressure()) {
            midiState.aftertouch = m.getChannelPressureValue() / 127.0f;
        } else if (m.isPitchWheel()) {
            midiState.pitchBend = (m.getPitchWheelValue() - 8192) / 8192.0f;
        }
    }

    const up94::GlobalMidiState scaledMidi = makeScaledMidi();

    const int   fxAType  = static_cast<int>(loadF("fxAType"));
    const float fxAMix   = loadF("fxAMix");
    const float fxAParam = loadF("fxAParam");
    const float fxAFb    = loadF("fxAFb");
    const int   fxBType  = static_cast<int>(loadF("fxBType"));
    const float fxBMix   = loadF("fxBMix");
    const float fxBParam = loadF("fxBParam");
    const float fxBFb    = loadF("fxBFb");
    const int   fxBtoA   = static_cast<int>(loadF("fxBtoA"));

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    const int n = buffer.getNumSamples();
    int wPos = telemetry.writePos.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) {
        float outL = 0.0f;
        float outR = 0.0f;
        for (auto& v : voices) {
            if (v.isActive()) {
                float vL = 0.0f, vR = 0.0f;
                v.processSampleStereo(vL, vR, vp, scaledMidi);
                outL += vL;
                outR += vR;
            }
        }
        dualFX.processStereo(outL, outR,
                             fxAType, fxAMix, fxAParam, fxAFb,
                             fxBType, fxBMix, fxBParam, fxBFb,
                             fxBtoA);
        left[i] = outL;
        right[i] = outR;
        telemetry.ring[wPos].store(0.5f * (outL + outR), std::memory_order_relaxed);
        wPos = (wPos + 1) & (ScopeTelemetry::kRingSize - 1);
    }
    telemetry.writePos.store(wPos, std::memory_order_release);

    // Publish live voice telemetry for animated scopes & dual filter display
    int activeCount = 0;
    const up94::Voice* lead = nullptr;
    for (const auto& v : voices) {
        if (v.isActive()) {
            ++activeCount;
            if (lead == nullptr || v.getLastPriEnv() + v.getLastSecEnv() > lead->getLastPriEnv() + lead->getLastSecEnv())
                lead = &v;
        }
    }
    telemetry.activeVoices.store(activeCount, std::memory_order_relaxed);
    if (lead != nullptr) {
        telemetry.priMorph.store(lead->getLastPriMorph(), std::memory_order_relaxed);
        telemetry.secMorph.store(lead->getLastSecMorph(), std::memory_order_relaxed);
        telemetry.priEnv.store(lead->getLastPriEnv(), std::memory_order_relaxed);
        telemetry.secEnv.store(lead->getLastSecEnv(), std::memory_order_relaxed);
        telemetry.auxEnv.store(lead->getLastAuxEnv(), std::memory_order_relaxed);
        telemetry.fg1.store(lead->getLastFg1(), std::memory_order_relaxed);
        telemetry.fg2.store(lead->getLastFg2(), std::memory_order_relaxed);
        telemetry.fg1Seg.store(lead->getLastFg1Seg(), std::memory_order_relaxed);
        telemetry.fg1Phase.store(lead->getLastFg1Phase(), std::memory_order_relaxed);
        telemetry.fg1Active.store(lead->isFg1Active(), std::memory_order_relaxed);
        telemetry.fg2Seg.store(lead->getLastFg2Seg(), std::memory_order_relaxed);
        telemetry.fg2Phase.store(lead->getLastFg2Phase(), std::memory_order_relaxed);
        telemetry.fg2Active.store(lead->isFg2Active(), std::memory_order_relaxed);
        telemetry.priEnvStage.store(lead->getPriEnvStage(), std::memory_order_relaxed);
        telemetry.priEnvProg.store(lead->getPriEnvProg(), std::memory_order_relaxed);
        telemetry.secEnvStage.store(lead->getSecEnvStage(), std::memory_order_relaxed);
        telemetry.secEnvProg.store(lead->getSecEnvProg(), std::memory_order_relaxed);
        telemetry.auxEnvStage.store(lead->getAuxEnvStage(), std::memory_order_relaxed);
        telemetry.auxEnvProg.store(lead->getAuxEnvProg(), std::memory_order_relaxed);
    } else {
        telemetry.priMorph.store(vp.primary.morph, std::memory_order_relaxed);
        telemetry.secMorph.store(vp.secondary.morph, std::memory_order_relaxed);
        telemetry.priEnv.store(0.0f, std::memory_order_relaxed);
        telemetry.secEnv.store(0.0f, std::memory_order_relaxed);
        telemetry.auxEnv.store(0.0f, std::memory_order_relaxed);
        telemetry.fg1.store(0.0f, std::memory_order_relaxed);
        telemetry.fg2.store(0.0f, std::memory_order_relaxed);
        telemetry.fg1Seg.store(0, std::memory_order_relaxed);
        telemetry.fg1Phase.store(0.0f, std::memory_order_relaxed);
        telemetry.fg1Active.store(false, std::memory_order_relaxed);
        telemetry.fg2Seg.store(0, std::memory_order_relaxed);
        telemetry.fg2Phase.store(0.0f, std::memory_order_relaxed);
        telemetry.fg2Active.store(false, std::memory_order_relaxed);
        telemetry.priEnvStage.store(0, std::memory_order_relaxed);
        telemetry.priEnvProg.store(0.0f, std::memory_order_relaxed);
        telemetry.secEnvStage.store(0, std::memory_order_relaxed);
        telemetry.secEnvProg.store(0.0f, std::memory_order_relaxed);
        telemetry.auxEnvStage.store(0, std::memory_order_relaxed);
        telemetry.auxEnvProg.store(0.0f, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* UltraProteusAudioProcessor::createEditor() {
    return new UltraProteusAudioProcessorEditor(*this);
}

void UltraProteusAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr) {
        xml->setAttribute("priSamplePath", primarySamplePath);
        xml->setAttribute("secSamplePath", secondarySamplePath);
        xml->setAttribute("priExbPresetIdx", primaryExbPresetIndex);
        xml->setAttribute("secExbPresetIdx", secondaryExbPresetIndex);
        xml->setAttribute("priAutoRemap", primaryAutoRemap);
        xml->setAttribute("secAutoRemap", secondaryAutoRemap);
        xml->setAttribute("presetName", presetManager.getCurrentPresetName());
        copyXmlToBinary(*xml, destData);
    }
}

void UltraProteusAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType())) {
        const juce::String pPath = xml->getStringAttribute("priSamplePath");
        const juce::String sPath = xml->getStringAttribute("secSamplePath");
        const juce::String pName = xml->getStringAttribute("presetName");
        primaryExbPresetIndex = xml->getIntAttribute("priExbPresetIdx", 0);
        secondaryExbPresetIndex = xml->getIntAttribute("secExbPresetIdx", 0);
        primaryAutoRemap = xml->getBoolAttribute("priAutoRemap", false);
        secondaryAutoRemap = xml->getBoolAttribute("secAutoRemap", false);
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        if (pPath.isNotEmpty() && juce::File(pPath).existsAsFile()) loadPrimarySample(juce::File(pPath));
        else if (pPath.isEmpty()) clearPrimarySample();
        if (sPath.isNotEmpty() && juce::File(sPath).existsAsFile()) loadSecondarySample(juce::File(sPath));
        else if (sPath.isEmpty()) clearSecondarySample();
        presetManager.setCurrentPresetName(pName);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new UltraProteusAudioProcessor();
}
