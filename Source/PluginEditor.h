#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UltraProLookAndFeel.h"
#include "LiveScopes.h"
#include <array>
#include <vector>

class UltraProteusAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer {
public:
    explicit UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor&);
    ~UltraProteusAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int kBaseWidth  = 900;
    static constexpr int kBaseHeight = 594;

    struct LayerWidgets {
        juce::ComboBox cubeBox;
        juce::ToggleButton revBtn { "REV" };
        juce::TextButton loadBtn { "LOAD WAV" };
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

    struct FGRow {
        juce::ComboBox typeBox;
        juce::Slider lvlSlider;
        juce::Slider msSlider;
        juce::ComboBox shapeBox;
        juce::ComboBox condBox;
        juce::Slider cvalSlider;
        juce::ComboBox destBox;
    };

    // Child container laid out at fixed 900x594 and scaled proportionally by the editor.
    class FaceplateContent : public juce::Component {
    public:
        explicit FaceplateContent(UltraProteusAudioProcessorEditor& ownerIn) : owner(ownerIn) {}
        void paint(juce::Graphics& g) override { owner.paintFaceplate(g); }
    private:
        UltraProteusAudioProcessorEditor& owner;
    };

    void timerCallback() override;
    void paintFaceplate(juce::Graphics& g);
    void setupLayer(LayerWidgets& lw, const juce::String& prefix, bool isPrimary);
    void setupCordMatrix();
    void setupFGEditor(std::array<FGRow, 8>& rows, const juce::String& pfx);
    void layoutLayer(LayerWidgets& lw, int yTop);
    void layoutFGRows(std::array<FGRow, 8>& rows);
    void updateTabVisibility();

    UltraProteusAudioProcessor& processor;
    UltraProLookAndFeel ultraLookAndFeel;
    FaceplateContent content;
    LiveScopes liveScopes;

    int activeTab = 0; // 0 = LAYERS, 1 = PATCHCORDS, 2 = FUNC GENS, 3 = SCOPES, 4 = FX A/B
    int activeFG = 0;  // 0 = FG1, 1 = FG2

    juce::TextButton tabLayersBtn { "LAYERS" };
    juce::TextButton tabCordsBtn  { "PATCHCORDS" };
    juce::TextButton tabFGBtn     { "FUNC GENS" };
    juce::TextButton tabScopesBtn { "SCOPES" };
    juce::TextButton tabFXBtn     { "FX A/B" };

    juce::TextButton fg1Btn { "FG 1" };
    juce::TextButton fg2Btn { "FG 2" };

    juce::Slider mixSlider, driveSlider, lfo1Slider, lfo2Slider, gainSlider;

    LayerWidgets pri, sec;
    juce::Slider auxDelay, auxA, auxH, auxD, auxS, auxR, auxAmt;

    // v0.6.0 Dual Digital FX (A/B) widgets
    juce::ComboBox fxATypeBox, fxBTypeBox;
    juce::Slider fxAMix, fxAParam, fxAFb;
    juce::Slider fxBMix, fxBParam, fxBFb;
    juce::Slider fxBtoA;

    // Note: NO {} initializers (MSVC rejects explicit ComboBox default ctor in list-init)
    std::array<CordRow, 10> noteOnRows;
    std::array<CordRow, 10> realtimeRows;
    std::array<FGRow, 8> fg1Rows;
    std::array<FGRow, 8> fg2Rows;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UltraProteusAudioProcessorEditor)
};
