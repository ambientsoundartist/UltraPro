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
    juce::Slider freqSlider, morphSlider, t2Slider, levelSlider, driveSlider, mixSlider, lfoSlider, gainSlider;
    juce::ToggleButton reverseBtn { "Filter Reverse" };

    juce::TextButton loadPriBtn { "Load Primary WAV" };
    juce::TextButton clearPriBtn { "X" };
    juce::Label priLabel;

    juce::TextButton loadSecBtn { "Load Secondary WAV" };
    juce::TextButton clearSecBtn { "X" };
    juce::Label secLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cubeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAtt, morphAtt, t2Att, levelAtt, driveAtt, mixAtt, lfoAtt, gainAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> reverseAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessorEditor)
};
