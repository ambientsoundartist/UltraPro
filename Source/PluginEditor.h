#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class UltraProteusAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor&);
    ~UltraProteusAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    UltraProteusAudioProcessor& processor;

    juce::ComboBox cubeBox;
    juce::Slider freqSlider, morphSlider, t2Slider, driveSlider, mixSlider, lfoSlider, gainSlider;
    juce::TextButton loadWavBtn { "Load WAV Sample" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cubeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAtt, morphAtt, t2Att, driveAtt, mixAtt, lfoAtt, gainAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessorEditor)
};
