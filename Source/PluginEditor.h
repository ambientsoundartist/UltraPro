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

    int activeTab = 0; // 0=LAYERS, 1=MATRIX, 2=FGs, 3=SCOPES, 4=FX, 5=PRESETS, 6=LFOs, 7=SAMPLES, 8=VOICE
    int activeFG = 0;  // 0 = FG1, 1 = FG2

    juce::TextButton tabLayersBtn { "LAYERS" };
    juce::TextButton tabCordsBtn  { "MATRIX" };
    juce::TextButton tabFGBtn     { "FUNC GENS" };
    juce::TextButton tabScopesBtn { "SCOPES" };
    juce::TextButton tabFXBtn      { "FX A/B" };
    juce::TextButton tabPresetsBtn { "PRESETS" };
    juce::TextButton tabLFOsBtn    { "LFOs" };
    juce::TextButton tabSamplesBtn { "SMP" };
    juce::TextButton tabVoiceBtn   { "VOICE" };
    juce::TextButton tabCtrlBtn    { "CTRL" };

    juce::TextButton fg1Btn { "FG 1" };
    juce::TextButton fg2Btn { "FG 2" };

    juce::Image collabBadge;
    juce::Slider mixSlider, driveSlider, lfo1Slider, lfo2Slider, gainSlider;

    LayerWidgets pri, sec;
    juce::Slider auxDelay, auxA, auxH, auxD, auxS, auxR, auxAmt;

    // v0.6.0 Dual Digital FX (A/B) widgets
    juce::ComboBox fxATypeBox, fxBTypeBox;
    juce::Slider fxAMix, fxAParam, fxAFb;
    juce::Slider fxBMix, fxBParam, fxBFb;
    juce::Slider fxBtoA;

    // v0.7.0 5-Waveform LFO Engine widgets
    juce::ComboBox lfo1ShapeBox, lfo2ShapeBox;
    juce::Slider lfo1RateEdit, lfo1Delay, lfo1Var, lfo1Amt;
    juce::Slider lfo2RateEdit, lfo2Delay, lfo2Var, lfo2Amt;

    // v0.8.0 Per-Layer Sample Controls
    struct SampleCtrlWidgets {
        juce::Slider start, trans, coarse, fine, dblDet, pan;
        juce::ToggleButton loopBtn     { "LOOP" };
        juce::ToggleButton revBtn      { "REVERSE" };
        juce::ToggleButton nonTransBtn { "NON-TRANS" };
    };
    SampleCtrlWidgets priSmp, secSmp;

    // v1.2.0 Direct Emulator X (.exb) preset selector + Auto-Tune pitch remap (SAMPLES tab)
    juce::ComboBox priExbBox, secExbBox;
    juce::ToggleButton priAutoTuneBtn { "AUTO-TUNE" };
    juce::ToggleButton secAutoTuneBtn { "AUTO-TUNE" };
    juce::String lastPriExbPath, lastSecExbPath;
    void syncExbControls();

    // v0.9.6 VOICE tab: Portamento (Rate, Shape, Mode)
    juce::Slider   priPortRate, secPortRate;
    juce::ComboBox priPortShapeBox, secPortShapeBox, portModeBox;

    // v0.9.7 VOICE tab: Crossfade / Cross-Switch
    juce::ComboBox xfadeModeBox, xfadeDirBox;
    juce::Slider   xfadeBal, xfadeAmt, xswPoint;

    // v0.9.12 CTRL tab: Controllers & Expression
    juce::Slider   pbRangeKnob, pressAmtKnob;
    juce::Slider   midiAAmtKnob, midiBAmtKnob, midiCAmtKnob, midiDAmtKnob;
    juce::ComboBox fs1DestBox, fs2DestBox, fs3DestBox;
    juce::ComboBox velCurveBox;

    void loadSelectedPreset();
    void saveCurrentPreset();
    void deleteSelectedPreset();
    void refreshPresetList();

    class PresetListModel : public juce::ListBoxModel {
    public:
        explicit PresetListModel(UltraProteusAudioProcessorEditor& o) : owner(o) {}
        int getNumRows() override { return owner.processor.getPresetManager().getPresetFiles().size(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override {
            if (selected) {
                g.setColour(juce::Colour(0xff285c14));
                g.fillRect(0, 0, w, h);
            } else if (row % 2 == 1) {
                g.setColour(juce::Colour(0x14ffffff));
                g.fillRect(0, 0, w, h);
            }
            const auto& files = owner.processor.getPresetManager().getPresetFiles();
            if (row >= 0 && row < files.size()) {
                g.setColour(selected ? juce::Colour(0xff84fa22) : juce::Colour(0xffe0e4e8));
                g.setFont(juce::FontOptions(12.5f, selected ? juce::Font::bold : juce::Font::plain));
                g.drawText(files[row].getFileNameWithoutExtension(), 12, 0, w - 24, h, juce::Justification::centredLeft);
            }
        }
        void selectedRowsChanged(int lastRow) override {
            const auto& files = owner.processor.getPresetManager().getPresetFiles();
            if (lastRow >= 0 && lastRow < files.size())
                owner.presetNameEdit.setText(files[lastRow].getFileNameWithoutExtension(), juce::dontSendNotification);
        }
        void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override {
            owner.presetListBox.selectRow(row);
            owner.loadSelectedPreset();
        }
    private:
        UltraProteusAudioProcessorEditor& owner;
    };

    PresetListModel presetListModel { *this };
    juce::TextEditor presetNameEdit;
    juce::TextButton presetSaveBtn    { "SAVE" };
    juce::TextButton presetLoadBtn    { "LOAD" };
    juce::TextButton presetDeleteBtn  { "DELETE" };
    juce::TextButton presetRefreshBtn { "REFRESH" };
    juce::TextButton presetOpenDirBtn { "OPEN DIR" };
    juce::ToggleButton presetCopyWavsBtn { "COPY WAVS" };
    juce::ListBox presetListBox;
    juce::Label presetStatusLabel;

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
