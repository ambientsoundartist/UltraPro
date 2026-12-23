#include "PluginEditor.h"

UltraProteusAudioProcessorEditor::UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(900, 560);

    auto& apvts = processor.getAPVTS();

    auto makeKnob = [this, &apvts](juce::Slider& s, const char* paramId) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 15);
        addAndMakeVisible(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, s));
    };

    // Master strip
    makeKnob(mixSlider, "layerMix");
    makeKnob(driveSlider, "drive");
    makeKnob(lfoSlider, "lfo1Rate");
    makeKnob(gainSlider, "gain");

    // Primary & Secondary independent layers
    setupLayer(pri, "pri", true);
    setupLayer(sec, "sec", false);

    // Aux DAHDSR strip
    makeKnob(auxDelay, "auxDelay");
    makeKnob(auxA, "auxA");
    makeKnob(auxH, "auxH");
    makeKnob(auxD, "auxD");
    makeKnob(auxS, "auxS");
    makeKnob(auxR, "auxR");
    makeKnob(auxAmt, "auxAmt");
}

void UltraProteusAudioProcessorEditor::setupLayer(LayerWidgets& lw, const juce::String& prefix, bool isPrimary) {
    auto& apvts = processor.getAPVTS();
    const auto& cubes = processor.getCubeLibrary().getCubes();
    for (int i = 0; i < static_cast<int>(cubes.size()); ++i) {
        lw.cubeBox.addItem(cubes[i].name, i + 1);
    }
    addAndMakeVisible(lw.cubeBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, prefix + "Cube", lw.cubeBox));

    lw.revBtn.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff58e69a));
    addAndMakeVisible(lw.revBtn);
    buttonAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, prefix + "Reverse", lw.revBtn));

    lw.loadBtn.setButtonText(isPrimary ? "Load Primary WAV" : "Load Secondary WAV");
    addAndMakeVisible(lw.loadBtn);
    addAndMakeVisible(lw.clearBtn);
    lw.fileLabel.setText(isPrimary ? processor.getPrimarySampleName() : processor.getSecondarySampleName(),
                         juce::dontSendNotification);
    lw.fileLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    lw.fileLabel.setFont(juce::FontOptions(12.0f));
    addAndMakeVisible(lw.fileLabel);

    lw.loadBtn.onClick = [this, &lw, isPrimary] {
        auto title = isPrimary ? "Select Primary WAV sample" : "Select Secondary WAV sample";
        auto chooser = std::make_shared<juce::FileChooser>(title, juce::File{}, "*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode, [this, &lw, isPrimary, chooser](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile()) {
                if (isPrimary) {
                    processor.loadPrimarySample(f);
                    lw.fileLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
                } else {
                    processor.loadSecondarySample(f);
                    lw.fileLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
                }
            }
        });
    };

    lw.clearBtn.onClick = [this, &lw, isPrimary] {
        if (isPrimary) {
            processor.clearPrimarySample();
            lw.fileLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
        } else {
            processor.clearSecondarySample();
            lw.fileLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
        }
    };

    auto makeKnob = [this, &apvts](juce::Slider& s, const juce::String& paramId) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 15);
        addAndMakeVisible(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, s));
    };

    makeKnob(lw.tone,   prefix + "Tone");
    makeKnob(lw.freq,   prefix + "Freq");
    makeKnob(lw.morph,  prefix + "Morph");
    makeKnob(lw.xform2, prefix + "Xform2");
    makeKnob(lw.level,  prefix + "Level");

    makeKnob(lw.envA, prefix + "A");
    makeKnob(lw.envH, prefix + "H");
    makeKnob(lw.envD, prefix + "D");
    makeKnob(lw.envS, prefix + "S");
    makeKnob(lw.envR, prefix + "R");
}

void UltraProteusAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff181a1e));

    // Top green backlit LCD header (widened so text never truncates)
    g.setColour(juce::Colour(0xff0d2f24));
    g.fillRoundedRectangle(18.0f, 14.0f, 864.0f, 52.0f, 6.0f);
    g.setColour(juce::Colour(0xff58e69a));
    g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
    g.drawText("E-MU ULTRAPROTEUS Z-PLANE v0.3.0  //  DUAL LAYER ENGINE", 32, 18, 520, 44, juce::Justification::centredLeft);

    // Master labels
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(10.5f));
    const char* mLabels[] = { "MIX", "DRIVE", "LFO 1", "GAIN" };
    for (int i = 0; i < 4; ++i) {
        g.drawText(mLabels[i], 572 + i * 74, 15, 62, 14, juce::Justification::centred);
    }

    auto drawLayerCard = [&](int yTop, const char* title) {
        g.setColour(juce::Colour(0xff23272e));
        g.fillRoundedRectangle(18.0f, static_cast<float>(yTop), 864.0f, 154.0f, 6.0f);
        g.setColour(juce::Colour(0xff58e69a));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText(title, 30, yTop + 6, 150, 18, juce::Justification::centredLeft);

        g.setFont(juce::FontOptions(10.5f));
        const char* fLabels[] = { "TONE*", "FREQ*", "MORPH", "XFORM2*", "LEVEL*" };
        for (int i = 0; i < 5; ++i) {
            g.setColour(i == 2 ? juce::Colour(0xff58e69a) : juce::Colours::lightgrey);
            g.drawText(fLabels[i], 30 + i * 82, yTop + 56, 72, 14, juce::Justification::centred);
        }

        g.setColour(juce::Colour(0xff7ec8e3));
        g.drawText("ALT VOL AHDSR (00-99)", 462, yTop + 38, 396, 14, juce::Justification::centredLeft);

        const char* eLabels[] = { "ATK", "HOLD", "DEC", "SUS", "REL" };
        g.setColour(juce::Colours::lightgrey);
        for (int i = 0; i < 5; ++i) {
            g.drawText(eLabels[i], 462 + i * 80, yTop + 56, 72, 14, juce::Justification::centred);
        }
    };

    drawLayerCard(78,  "PRIMARY LAYER");
    drawLayerCard(244, "SECONDARY LAYER");

    // Shared Aux DAHDSR panel
    g.setColour(juce::Colour(0xff23272e));
    g.fillRoundedRectangle(18.0f, 410.0f, 864.0f, 114.0f, 6.0f);
    g.setColour(juce::Colour(0xff7ec8e3));
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    g.drawText("AUX DAHDSR  ->  Z-PLANE MORPH (REALTIME)", 30, 416, 400, 18, juce::Justification::centredLeft);

    const char* aLabels[] = { "DELAY", "ATK", "HOLD", "DEC", "SUS", "REL", "AMT" };
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(10.5f));
    for (int i = 0; i < 7; ++i) {
        g.drawText(aLabels[i], 30 + i * 86, 438, 72, 14, juce::Justification::centred);
    }

    g.setColour(juce::Colours::grey);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("* Latched at Note-On  |  MORPH is Realtime  |  MIX: 0.00 = Primary, 1.00 = Secondary",
               28, 532, 844, 18, juce::Justification::centredRight);
}

void UltraProteusAudioProcessorEditor::layoutLayer(LayerWidgets& lw, int yTop) {
    lw.loadBtn.setBounds(182, yTop + 6, 150, 24);
    lw.clearBtn.setBounds(336, yTop + 6, 26, 24);
    lw.fileLabel.setBounds(368, yTop + 6, 240, 24);
    lw.cubeBox.setBounds(624, yTop + 6, 174, 24);
    lw.revBtn.setBounds(806, yTop + 6, 62, 24);

    lw.tone.setBounds(30, yTop + 72, 72, 72);
    lw.freq.setBounds(112, yTop + 72, 72, 72);
    lw.morph.setBounds(194, yTop + 72, 72, 72);
    lw.xform2.setBounds(276, yTop + 72, 72, 72);
    lw.level.setBounds(358, yTop + 72, 72, 72);

    lw.envA.setBounds(462, yTop + 72, 72, 72);
    lw.envH.setBounds(542, yTop + 72, 72, 72);
    lw.envD.setBounds(622, yTop + 72, 72, 72);
    lw.envS.setBounds(702, yTop + 72, 72, 72);
    lw.envR.setBounds(782, yTop + 72, 72, 72);
}

void UltraProteusAudioProcessorEditor::resized() {
    mixSlider.setBounds(572, 27, 62, 36);
    driveSlider.setBounds(646, 27, 62, 36);
    lfoSlider.setBounds(720, 27, 62, 36);
    gainSlider.setBounds(794, 27, 62, 36);

    layoutLayer(pri, 78);
    layoutLayer(sec, 244);

    auxDelay.setBounds(30, 454, 72, 64);
    auxA.setBounds(116, 454, 72, 64);
    auxH.setBounds(202, 454, 72, 64);
    auxD.setBounds(288, 454, 72, 64);
    auxS.setBounds(374, 454, 72, 64);
    auxR.setBounds(460, 454, 72, 64);
    auxAmt.setBounds(546, 454, 72, 64);
}
