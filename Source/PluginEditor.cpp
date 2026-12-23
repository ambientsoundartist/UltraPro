#include "PluginEditor.h"

UltraProteusAudioProcessorEditor::UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(900, 588);

    auto& apvts = processor.getAPVTS();

    auto makeKnob = [this, &apvts](juce::Slider& s, const char* paramId) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 15);
        addAndMakeVisible(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, s));
    };

    // Master strip knobs (full-size in taller header)
    makeKnob(mixSlider, "layerMix");
    makeKnob(driveSlider, "drive");
    makeKnob(lfo1Slider, "lfo1Rate");
    makeKnob(lfo2Slider, "lfo2Rate");
    makeKnob(gainSlider, "gain");

    // Tab buttons
    addAndMakeVisible(tabLayersBtn);
    addAndMakeVisible(tabCordsBtn);
    tabLayersBtn.onClick = [this] { activeTab = 0; updateTabVisibility(); repaint(); };
    tabCordsBtn.onClick  = [this] { activeTab = 1; updateTabVisibility(); repaint(); };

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

    // 10 Note-On + 10 Realtime PatchCord Matrix
    setupCordMatrix();
    updateTabVisibility();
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

void UltraProteusAudioProcessorEditor::setupCordMatrix() {
    auto& apvts = processor.getAPVTS();

    for (int i = 0; i < 10; ++i) {
        const juce::String idx = juce::String(i);

        // Note-On cord row
        auto& nr = noteOnRows[i];
        for (int s = 0; s < (int)up94::NoteOnSource::Count; ++s)
            nr.srcBox.addItem(up94::ModMatrix::noteOnSourceName(s), s + 1);
        for (int d = 0; d < (int)up94::NoteOnDest::Count; ++d)
            nr.dstBox.addItem(up94::ModMatrix::noteOnDestName(d), d + 1);
        nr.amtSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        nr.amtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
        addChildComponent(nr.srcBox);
        addChildComponent(nr.dstBox);
        addChildComponent(nr.amtSlider);
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "nSrc" + idx, nr.srcBox));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "nDst" + idx, nr.dstBox));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nAmt" + idx, nr.amtSlider));

        // Realtime cord row
        auto& rr = realtimeRows[i];
        for (int s = 0; s < (int)up94::RealtimeSource::Count; ++s)
            rr.srcBox.addItem(up94::ModMatrix::realtimeSourceName(s), s + 1);
        for (int d = 0; d < (int)up94::RealtimeDest::Count; ++d)
            rr.dstBox.addItem(up94::ModMatrix::realtimeDestName(d), d + 1);
        rr.amtSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        rr.amtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
        addChildComponent(rr.srcBox);
        addChildComponent(rr.dstBox);
        addChildComponent(rr.amtSlider);
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rSrc" + idx, rr.srcBox));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rDst" + idx, rr.dstBox));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rAmt" + idx, rr.amtSlider));
    }
}

void UltraProteusAudioProcessorEditor::updateTabVisibility() {
    const bool showLayers = (activeTab == 0);
    const bool showCords  = (activeTab == 1);

    auto setLayerVis = [&](LayerWidgets& lw, bool v) {
        lw.cubeBox.setVisible(v); lw.revBtn.setVisible(v);
        lw.loadBtn.setVisible(v); lw.clearBtn.setVisible(v); lw.fileLabel.setVisible(v);
        lw.tone.setVisible(v); lw.freq.setVisible(v); lw.morph.setVisible(v);
        lw.xform2.setVisible(v); lw.level.setVisible(v);
        lw.envA.setVisible(v); lw.envH.setVisible(v); lw.envD.setVisible(v);
        lw.envS.setVisible(v); lw.envR.setVisible(v);
    };

    setLayerVis(pri, showLayers);
    setLayerVis(sec, showLayers);
    auxDelay.setVisible(showLayers); auxA.setVisible(showLayers); auxH.setVisible(showLayers);
    auxD.setVisible(showLayers); auxS.setVisible(showLayers); auxR.setVisible(showLayers);
    auxAmt.setVisible(showLayers);

    for (int i = 0; i < 10; ++i) {
        noteOnRows[i].srcBox.setVisible(showCords);
        noteOnRows[i].dstBox.setVisible(showCords);
        noteOnRows[i].amtSlider.setVisible(showCords);
        realtimeRows[i].srcBox.setVisible(showCords);
        realtimeRows[i].dstBox.setVisible(showCords);
        realtimeRows[i].amtSlider.setVisible(showCords);
    }

    tabLayersBtn.setColour(juce::TextButton::buttonColourId, showLayers ? juce::Colour(0xff195e44) : juce::Colour(0xff252930));
    tabCordsBtn.setColour(juce::TextButton::buttonColourId,  showCords  ? juce::Colour(0xff195e44) : juce::Colour(0xff252930));
}

void UltraProteusAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff181a1e));

    // Top backlit LCD header (taller 80px so master rotary knobs look crisp and full-size)
    g.setColour(juce::Colour(0xff0d2f24));
    g.fillRoundedRectangle(18.0f, 12.0f, 864.0f, 80.0f, 6.0f);
    g.setColour(juce::Colour(0xff58e69a));
    g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
    g.drawText("E-MU ULTRAPROTEUS Z-PLANE v0.4.0", 30, 18, 430, 26, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff9ceec0));
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("DUAL LAYER  //  14-POLE CUBE  //  10+10 PATCHCORDS", 30, 42, 430, 16, juce::Justification::centredLeft);

    // Master labels
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(10.5f));
    const char* mLabels[] = { "MIX", "DRIVE", "LFO 1", "LFO 2", "GAIN" };
    for (int i = 0; i < 5; ++i) {
        g.drawText(mLabels[i], 516 + i * 72, 16, 62, 14, juce::Justification::centred);
    }

    if (activeTab == 0) {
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

        drawLayerCard(106, "PRIMARY LAYER");
        drawLayerCard(272, "SECONDARY LAYER");

        g.setColour(juce::Colour(0xff23272e));
        g.fillRoundedRectangle(18.0f, 438.0f, 864.0f, 114.0f, 6.0f);
        g.setColour(juce::Colour(0xff7ec8e3));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("AUX DAHDSR  (PATCH VIA PATCHCORDS TAB)", 30, 444, 420, 18, juce::Justification::centredLeft);

        const char* aLabels[] = { "DELAY", "ATK", "HOLD", "DEC", "SUS", "REL", "AMT" };
        g.setColour(juce::Colours::lightgrey);
        g.setFont(juce::FontOptions(10.5f));
        for (int i = 0; i < 7; ++i) {
            g.drawText(aLabels[i], 30 + i * 86, 466, 72, 14, juce::Justification::centred);
        }
    } else {
        // PatchCords 10+10 view
        g.setColour(juce::Colour(0xff23272e));
        g.fillRoundedRectangle(18.0f, 106.0f, 424.0f, 446.0f, 6.0f);
        g.fillRoundedRectangle(458.0f, 106.0f, 424.0f, 446.0f, 6.0f);

        g.setColour(juce::Colour(0xff7ec8e3));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("NOTE-ON PATCHCORDS (10)", 32, 116, 390, 20, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff58e69a));
        g.drawText("REALTIME PATCHCORDS (10)", 472, 116, 390, 20, juce::Justification::centredLeft);

        g.setColour(juce::Colours::grey);
        g.setFont(juce::FontOptions(10.5f));
        g.drawText("SOURCE", 32, 140, 120, 14, juce::Justification::centredLeft);
        g.drawText("DESTINATION*", 158, 140, 120, 14, juce::Justification::centredLeft);
        g.drawText("AMOUNT (-128..+127)", 284, 140, 144, 14, juce::Justification::centredLeft);

        g.drawText("SOURCE", 472, 140, 120, 14, juce::Justification::centredLeft);
        g.drawText("DESTINATION", 598, 140, 120, 14, juce::Justification::centredLeft);
        g.drawText("AMOUNT (-128..+127)", 724, 140, 144, 14, juce::Justification::centredLeft);
    }

    g.setColour(juce::Colours::grey);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("* Latched at Note-On  |  MORPH is Realtime  |  CC1-4 = MIDI A-D  |  MIX: 0.00 = Pri, 1.00 = Sec",
               28, 560, 844, 18, juce::Justification::centredRight);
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
    tabLayersBtn.setBounds(30, 62, 110, 22);
    tabCordsBtn.setBounds(148, 62, 160, 22);

    // Master knobs (full 62x58 so rotary arc + value box are crisp!)
    mixSlider.setBounds(516, 30, 62, 58);
    driveSlider.setBounds(588, 30, 62, 58);
    lfo1Slider.setBounds(660, 30, 62, 58);
    lfo2Slider.setBounds(732, 30, 62, 58);
    gainSlider.setBounds(804, 30, 62, 58);

    layoutLayer(pri, 106);
    layoutLayer(sec, 272);

    auxDelay.setBounds(30, 482, 72, 64);
    auxA.setBounds(116, 482, 72, 64);
    auxH.setBounds(202, 482, 72, 64);
    auxD.setBounds(288, 482, 72, 64);
    auxS.setBounds(374, 482, 72, 64);
    auxR.setBounds(460, 482, 72, 64);
    auxAmt.setBounds(546, 482, 72, 64);

    // 10+10 PatchCord matrix rows
    for (int i = 0; i < 10; ++i) {
        const int y = 160 + i * 38;
        noteOnRows[i].srcBox.setBounds(32, y, 120, 26);
        noteOnRows[i].dstBox.setBounds(158, y, 120, 26);
        noteOnRows[i].amtSlider.setBounds(284, y, 144, 26);

        realtimeRows[i].srcBox.setBounds(472, y, 120, 26);
        realtimeRows[i].dstBox.setBounds(598, y, 120, 26);
        realtimeRows[i].amtSlider.setBounds(724, y, 144, 26);
    }
}
