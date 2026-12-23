#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <vector>

class UltraProteusAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor&);
    ~UltraProteusAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct LayerWidgets {
        juce::ComboBox cubeBox;
        juce::ToggleButton revBtn { "Rev" };
        juce::TextButton loadBtn { "Load WAV" };
        juce::TextButton clearBtn { "X" };
        juce::Label fileLabel;
        juce::Slider tone, freq, morph, xform2, level;
        juce::Slider envA, envH, envD, envS, envR;
    };

    void setupLayer(LayerWidgets& lw, const juce::String& prefix, bool isPrimary);
    void layoutLayer(LayerWidgets& lw, int yTop);

    UltraProteusAudioProcessor& processor;

    // Master strip
    juce::Slider mixSlider, driveSlider, lfoSlider, gainSlider;

    // Independent layers
    LayerWidgets pri, sec;

    // Shared Aux DAHDSR strip
    juce::Slider auxDelay, auxA, auxH, auxD, auxS, auxR, auxAmt;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessorEditor)
};
