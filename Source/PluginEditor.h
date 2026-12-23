#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>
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

    struct CordRow {
        juce::ComboBox srcBox;
        juce::ComboBox dstBox;
        juce::Slider amtSlider;
    };

    void setupLayer(LayerWidgets& lw, const juce::String& prefix, bool isPrimary);
    void setupCordMatrix();
    void layoutLayer(LayerWidgets& lw, int yTop);
    void updateTabVisibility();

    UltraProteusAudioProcessor& processor;
    int activeTab = 0; // 0 = LAYERS, 1 = PATCHCORDS

    juce::TextButton tabLayersBtn { "LAYERS" };
    juce::TextButton tabCordsBtn  { "PATCHCORDS (10+10)" };

    // Master strip (tall header so rotary knobs render full-size)
    juce::Slider mixSlider, driveSlider, lfo1Slider, lfo2Slider, gainSlider;

    // Independent layers + Aux DAHDSR (Tab 0)
    LayerWidgets pri, sec;
    juce::Slider auxDelay, auxA, auxH, auxD, auxS, auxR, auxAmt;

    // 10 Note-On + 10 Realtime PatchCords (Tab 1)
    std::array<CordRow, 10> noteOnRows{};
    std::array<CordRow, 10> realtimeRows{};

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessorEditor)
};
