#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "DSP/Voice.h"
#include "DSP/ExbLoader.h"
#include "DSP/ZPlaneCubeLibrary.h"
#include "DSP/DualEffects.h"
#include "PresetManager.h"
#include <array>
#include <atomic>
#include <vector>

struct ScopeTelemetry {
    static constexpr int kRingSize = 512;

    std::array<std::atomic<float>, kRingSize> ring{};
    std::atomic<int> writePos { 0 };

    std::atomic<int> activeVoices { 0 };
    std::atomic<float> priMorph { 0.2f };
    std::atomic<float> secMorph { 0.35f };
    std::atomic<float> priEnv { 0.0f };
    std::atomic<float> secEnv { 0.0f };
    std::atomic<float> auxEnv { 0.0f };
    std::atomic<float> fg1 { 0.0f };
    std::atomic<float> fg2 { 0.0f };
    std::atomic<int> fg1Seg { 0 };
    std::atomic<float> fg1Phase { 0.0f };
    std::atomic<bool> fg1Active { false };
    std::atomic<int> fg2Seg { 0 };
    std::atomic<float> fg2Phase { 0.0f };
    std::atomic<bool> fg2Active { false };
    std::atomic<int> priEnvStage { 0 };
    std::atomic<float> priEnvProg { 0.0f };
    std::atomic<int> secEnvStage { 0 };
    std::atomic<float> secEnvProg { 0.0f };
    std::atomic<int> auxEnvStage { 0 };
    std::atomic<float> auxEnvProg { 0.0f };
    std::atomic<double> sampleRate { 44100.0 };
};

class UltraProteusAudioProcessor : public juce::AudioProcessor {
public:
    static constexpr int kMaxVoices = 32;

    UltraProteusAudioProcessor();
    ~UltraProteusAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "UltraProteus Z-Plane"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init Z-Plane"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const up94::ZPlaneCubeLibrary& getCubeLibrary() const noexcept { return cubeLibrary; }
    const ScopeTelemetry& getScopeTelemetry() const noexcept { return telemetry; }
    PresetManager& getPresetManager() noexcept { return presetManager; }
    const PresetManager& getPresetManager() const noexcept { return presetManager; }

    void loadPrimarySample(const juce::File& wavFile);
    void loadSecondarySample(const juce::File& wavFile);
    void clearPrimarySample();
    void clearSecondarySample();

    juce::String getPrimarySampleName() const { return primarySampleName; }
    juce::String getSecondarySampleName() const { return secondarySampleName; }
    juce::String getPrimarySamplePath() const { return primarySamplePath; }
    juce::String getSecondarySamplePath() const { return secondarySamplePath; }
    up94::SampleLoopInfo getPrimarySampleLoop() const noexcept { return primarySampleLoop; }
    up94::SampleLoopInfo getSecondarySampleLoop() const noexcept { return secondarySampleLoop; }
    int getPrimaryZoneCount() const { const juce::ScopedLock sl(sampleLock); return static_cast<int>(primaryMulti.size()); }
    int getSecondaryZoneCount() const { const juce::ScopedLock sl(sampleLock); return static_cast<int>(secondaryMulti.size()); }
    std::vector<up94::ZoneRangeView> getPrimaryZoneRanges() const { const juce::ScopedLock sl(sampleLock); return primaryMulti.getZoneRanges(); }
    std::vector<up94::ZoneRangeView> getSecondaryZoneRanges() const { const juce::ScopedLock sl(sampleLock); return secondaryMulti.getZoneRanges(); }

    // v1.2.0 Direct Emulator X (.exb + SamplePool/*.ebl) controls
    bool isPrimaryExb() const noexcept { return !primaryExbPresets.empty(); }
    bool isSecondaryExb() const noexcept { return !secondaryExbPresets.empty(); }
    const std::vector<up94::ExbPresetInfo>& getPrimaryExbPresets() const noexcept { return primaryExbPresets; }
    const std::vector<up94::ExbPresetInfo>& getSecondaryExbPresets() const noexcept { return secondaryExbPresets; }
    int getPrimaryExbPresetIndex() const noexcept { return primaryExbPresetIndex; }
    int getSecondaryExbPresetIndex() const noexcept { return secondaryExbPresetIndex; }
    void setPrimaryExbPreset(int presetIndex);
    void setSecondaryExbPreset(int presetIndex);
    bool getPrimaryAutoRemap() const noexcept { return primaryAutoRemap; }
    bool getSecondaryAutoRemap() const noexcept { return secondaryAutoRemap; }
    void setPrimaryAutoRemap(bool enabled);
    void setSecondaryAutoRemap(bool enabled);
    juce::String getPrimaryLoadError() const { return primaryLoadError; }
    juce::String getSecondaryLoadError() const { return secondaryLoadError; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();
    void syncModMatrixFromAPVTS();
    void syncFGsFromAPVTS();
    bool readWavFile(const juce::File& wavFile, std::vector<float>& destL, std::vector<float>& destR,
                     double& outSampleRate, up94::SampleLoopInfo& outLoop, double& outRootNote);
    bool readSfzFile(const juce::File& sfzFile, up94::MultiSample& outMs, up94::SampleLoopInfo& firstLoop);

    juce::AudioProcessorValueTreeState apvts;
    up94::ZPlaneCubeLibrary cubeLibrary;
    up94::ModMatrix modMatrix;
    std::array<up94::FGSegment, 8> fg1Segs{};
    std::array<up94::FGSegment, 8> fg2Segs{};

    std::array<up94::Voice, kMaxVoices> voices{};
    int nextVoiceIndex = 0;
    up94::GlobalMidiState midiState{};
    // v0.9.6 Polyphonic Portamento chord note history (Mono .. Poly 5 keys)
    std::array<int, 5> prevChordNotes { -1, -1, -1, -1, -1 };
    std::array<int, 5> currChordNotes { -1, -1, -1, -1, -1 };
    int heldKeysCount = 0;
    int chordNoteIdx = 0;
    int lastMonoNote = -1;
    ScopeTelemetry telemetry{};
    up94::DualEffects dualFX;
    PresetManager presetManager;

    mutable juce::CriticalSection sampleLock;
    up94::MultiSample primaryMulti;
    up94::MultiSample secondaryMulti;
    double primarySampleRate = 44100.0;
    double secondarySampleRate = 44100.0;
    double primarySampleRoot = 60.0;
    double secondarySampleRoot = 60.0;
    up94::SampleLoopInfo primarySampleLoop{};
    up94::SampleLoopInfo secondarySampleLoop{};
    juce::String primarySampleName { "(empty)" };
    juce::String secondarySampleName { "(empty)" };
    juce::String primarySamplePath;
    juce::String secondarySamplePath;
    juce::String primaryLoadError;
    juce::String secondaryLoadError;

    std::vector<up94::ExbPresetInfo> primaryExbPresets;
    std::vector<up94::ExbPresetInfo> secondaryExbPresets;
    int primaryExbPresetIndex = 0;
    int secondaryExbPresetIndex = 0;
    bool primaryAutoRemap = false;
    bool secondaryAutoRemap = false;

    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessor)
};
