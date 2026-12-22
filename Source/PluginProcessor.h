#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "DSP/Voice.h"
#include "DSP/ZPlaneCubeLibrary.h"
#include <array>
#include <vector>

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

    void loadUserSample(const juce::File& wavFile);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();
    void initDefaultPatchCordsAndFGs();

    juce::AudioProcessorValueTreeState apvts;
    up94::ZPlaneCubeLibrary cubeLibrary;
    up94::ModMatrix modMatrix;
    std::array<up94::FGSegment, 8> defaultFG1{};
    std::array<up94::FGSegment, 8> defaultFG2{};

    std::array<up94::Voice, kMaxVoices> voices{};
    int nextVoiceIndex = 0;
    float modWheel = 0.0f;
    float pitchBend = 0.0f;

    std::vector<float> userSampleData;
    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessor)
};
