#include "PluginProcessor.h"
#include "PluginEditor.h"

UltraProteusAudioProcessor::UltraProteusAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParams()) {
    formatManager.registerBasicFormats();
    initDefaultFGs();
    syncModMatrixFromAPVTS();
}

void UltraProteusAudioProcessor::initDefaultFGs() {
    // FG1: 8-stage morph sweep with conditional loop while gate is held
    defaultFG1[0] = { 0.85f, 0.12f, up94::FGShape::Exp1, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG1[1] = { 0.15f, 0.40f, up94::FGShape::SCurve, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG1[2] = { 0.95f, 0.35f, up94::FGShape::Log1, up94::FGJumpCondition::IfGateHeld, 1, 64, 0 };
    defaultFG1[3] = { 0.00f, 0.60f, up94::FGShape::Exp2, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG1[4] = { 0.00f, 0.25f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG1[5] = { 0.00f, 0.25f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG1[6] = { 0.00f, 0.25f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG1[7] = { 0.00f, 0.25f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };

    // FG2: Velocity-conditional jump demo ("Jump to seg 4 if velocity < 84")
    defaultFG2[0] = { 0.70f, 0.05f, up94::FGShape::Log2, up94::FGJumpCondition::IfVelocityLessThan, 4, 84, 1 };
    defaultFG2[1] = { 0.25f, 0.25f, up94::FGShape::Exp1, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG2[2] = { 0.50f, 0.35f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG2[3] = { 0.00f, 0.50f, up94::FGShape::Exp2, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG2[4] = { 0.20f, 0.18f, up94::FGShape::SCurve, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG2[5] = { 0.00f, 0.40f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG2[6] = { 0.00f, 0.20f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
    defaultFG2[7] = { 0.00f, 0.20f, up94::FGShape::Linear, up94::FGJumpCondition::None, 0, 64, 0 };
}

juce::AudioProcessorValueTreeState::ParameterLayout UltraProteusAudioProcessor::createParams() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Master / Global
    p.push_back(std::make_unique<juce::AudioParameterFloat>("layerMix", "Layer Mix", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("drive", "Filter Drive", 0.25f, 3.0f, 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lfo1Rate", "LFO 1 Rate", 0.05f, 25.0f, 1.6f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lfo2Rate", "LFO 2 Rate", 0.05f, 25.0f, 0.7f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Master Gain", 0.0f, 1.0f, 0.35f));

    // Primary Layer: LP Tone + Z-Plane + Alt Vol AHDSR (0..99)
    p.push_back(std::make_unique<juce::AudioParameterInt>("priCube", "Pri Cube", 0, 11, 1));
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

    // Secondary Layer: LP Tone + Z-Plane + Alt Vol AHDSR (0..99)
    p.push_back(std::make_unique<juce::AudioParameterInt>("secCube", "Sec Cube", 0, 11, 0));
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

    // Shared Aux DAHDSR Envelope (Delay 0..127, A/H/D/S/R 0..99, Amount -1..+1)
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

void UltraProteusAudioProcessor::prepareToPlay(double sampleRate, int) {
    for (auto& v : voices) {
        v.prepare(sampleRate);
    }
}

bool UltraProteusAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

bool UltraProteusAudioProcessor::readWavFile(const juce::File& wavFile, std::vector<float>& dest, double& outSampleRate) {
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(wavFile));
    if (reader == nullptr) return false;
    juce::AudioBuffer<float> tmp(1, static_cast<int>(reader->lengthInSamples));
    reader->read(&tmp, 0, tmp.getNumSamples(), 0, true, false);
    dest.assign(tmp.getReadPointer(0), tmp.getReadPointer(0) + tmp.getNumSamples());
    outSampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    return true;
}

void UltraProteusAudioProcessor::loadPrimarySample(const juce::File& wavFile) {
    if (!readWavFile(wavFile, primarySampleData, primarySampleRate)) return;
    primarySampleName = wavFile.getFileName();
    for (auto& v : voices) v.setPrimarySample(&primarySampleData, primarySampleRate);
}

void UltraProteusAudioProcessor::loadSecondarySample(const juce::File& wavFile) {
    if (!readWavFile(wavFile, secondarySampleData, secondarySampleRate)) return;
    secondarySampleName = wavFile.getFileName();
    for (auto& v : voices) v.setSecondarySample(&secondarySampleData, secondarySampleRate);
}

void UltraProteusAudioProcessor::clearPrimarySample() {
    primarySampleData.clear();
    primarySampleName = "(empty)";
    for (auto& v : voices) v.setPrimarySample(nullptr);
}

void UltraProteusAudioProcessor::clearSecondarySample() {
    secondarySampleData.clear();
    secondarySampleName = "(empty)";
    for (auto& v : voices) v.setSecondarySample(nullptr);
}

void UltraProteusAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    syncModMatrixFromAPVTS();

    auto loadF = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };

    up94::VoiceParams vp;
    vp.layerMix   = loadF("layerMix");
    vp.drive      = loadF("drive");
    vp.lfo1RateHz = loadF("lfo1Rate");
    vp.lfo2RateHz = loadF("lfo2Rate");
    vp.masterGain = loadF("gain");
    vp.modMatrix  = &modMatrix;
    vp.fg1Segs    = defaultFG1;
    vp.fg2Segs    = defaultFG2;

    // Primary layer params
    vp.primary.cubeIndex     = static_cast<int>(loadF("priCube"));
    vp.primary.cube          = cubeLibrary.getCube(vp.primary.cubeIndex);
    vp.primary.tone          = loadF("priTone");
    vp.primary.freq          = loadF("priFreq");
    vp.primary.morph         = loadF("priMorph");
    vp.primary.transform2    = loadF("priXform2");
    vp.primary.filterLevel   = loadF("priLevel");
    vp.primary.filterReverse = loadF("priReverse") > 0.5f;
    vp.primary.ampEnv        = { 0.0f, loadF("priA"), loadF("priH"), loadF("priD"), loadF("priS"), loadF("priR"), 1.0f };

    // Secondary layer params
    vp.secondary.cubeIndex     = static_cast<int>(loadF("secCube"));
    vp.secondary.cube          = cubeLibrary.getCube(vp.secondary.cubeIndex);
    vp.secondary.tone          = loadF("secTone");
    vp.secondary.freq          = loadF("secFreq");
    vp.secondary.morph         = loadF("secMorph");
    vp.secondary.transform2    = loadF("secXform2");
    vp.secondary.filterLevel   = loadF("secLevel");
    vp.secondary.filterReverse = loadF("secReverse") > 0.5f;
    vp.secondary.ampEnv        = { 0.0f, loadF("secA"), loadF("secH"), loadF("secD"), loadF("secS"), loadF("secR"), 1.0f };

    // Shared Aux DAHDSR params
    vp.auxEnv = { loadF("auxDelay"), loadF("auxA"), loadF("auxH"), loadF("auxD"), loadF("auxS"), loadF("auxR"), loadF("auxAmt") };

    for (const auto meta : midiMessages) {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) {
            auto& v = voices[nextVoiceIndex];
            nextVoiceIndex = (nextVoiceIndex + 1) % kMaxVoices;
            v.noteOn(m.getNoteNumber(), m.getFloatVelocity(), vp, midiState);
        } else if (m.isNoteOff()) {
            for (auto& v : voices) {
                if (v.isActive() && v.getNote() == m.getNoteNumber()) v.noteOff();
            }
        } else if (m.isController()) {
            const int cc = m.getControllerNumber();
            const float val = m.getControllerValue() / 127.0f;
            if (cc == 1) { midiState.modWheel = val; midiState.midiA = val; }
            else if (cc == 2) midiState.midiB = val;
            else if (cc == 3) midiState.midiC = val;
            else if (cc == 4) midiState.midiD = val;
        } else if (m.isChannelPressure()) {
            midiState.aftertouch = m.getChannelPressureValue() / 127.0f;
        } else if (m.isPitchWheel()) {
            midiState.pitchBend = (m.getPitchWheelValue() - 8192) / 8192.0f;
        }
    }

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    const int n = buffer.getNumSamples();
    for (int i = 0; i < n; ++i) {
        float sum = 0.0f;
        for (auto& v : voices) {
            if (v.isActive()) sum += v.processSample(vp, midiState);
        }
        left[i] = sum;
        right[i] = sum;
    }
}

juce::AudioProcessorEditor* UltraProteusAudioProcessor::createEditor() {
    return new UltraProteusAudioProcessorEditor(*this);
}

void UltraProteusAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void UltraProteusAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType())) {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new UltraProteusAudioProcessor();
}
