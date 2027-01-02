#include "PluginEditor.h"
#include "BinaryData.h"

UltraProteusAudioProcessorEditor::UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), content(*this), liveScopes(p) {
    setLookAndFeel(&ultraLookAndFeel);
    content.setLookAndFeel(&ultraLookAndFeel);
    collabBadge = juce::ImageCache::getFromMemory(BinaryData::collab_badge_png, BinaryData::collab_badge_pngSize);
    content.setSize(kBaseWidth, kBaseHeight);
    addAndMakeVisible(content);

    auto& apvts = processor.getAPVTS();

    auto makeKnob = [this, &apvts](juce::Slider& s, const char* paramId) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 15);
        content.addAndMakeVisible(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, s));
    };

    makeKnob(mixSlider, "layerMix");
    makeKnob(driveSlider, "drive");
    makeKnob(lfo1Slider, "lfo1Rate");
    makeKnob(lfo2Slider, "lfo2Rate");
    makeKnob(gainSlider, "gain");

    content.addAndMakeVisible(tabLayersBtn);
    content.addAndMakeVisible(tabCordsBtn);
    content.addAndMakeVisible(tabFGBtn);
    content.addAndMakeVisible(tabScopesBtn);
    content.addAndMakeVisible(tabFXBtn);
    content.addAndMakeVisible(tabPresetsBtn);
    content.addAndMakeVisible(tabLFOsBtn);
    content.addAndMakeVisible(tabSamplesBtn);
    content.addAndMakeVisible(tabVoiceBtn);
    content.addAndMakeVisible(tabCtrlBtn);
    content.addChildComponent(liveScopes);
    tabLayersBtn.onClick = [this] { activeTab = 0; updateTabVisibility(); content.repaint(); };
    tabCordsBtn.onClick  = [this] { activeTab = 1; updateTabVisibility(); content.repaint(); };
    tabFGBtn.onClick     = [this] { activeTab = 2; updateTabVisibility(); content.repaint(); };
    tabScopesBtn.onClick = [this] { activeTab = 3; updateTabVisibility(); content.repaint(); };
    tabFXBtn.onClick      = [this] { activeTab = 4; updateTabVisibility(); content.repaint(); };
    tabPresetsBtn.onClick = [this] { activeTab = 5; refreshPresetList(); updateTabVisibility(); content.repaint(); };
    tabLFOsBtn.onClick    = [this] { activeTab = 6; updateTabVisibility(); content.repaint(); };
    tabSamplesBtn.onClick = [this] { activeTab = 7; updateTabVisibility(); content.repaint(); };
    tabVoiceBtn.onClick   = [this] { activeTab = 8; updateTabVisibility(); content.repaint(); };
    tabCtrlBtn.onClick    = [this] { activeTab = 9; updateTabVisibility(); content.repaint(); };

    content.addChildComponent(fg1Btn);
    content.addChildComponent(fg2Btn);
    fg1Btn.onClick = [this] { activeFG = 0; updateTabVisibility(); content.repaint(); };
    fg2Btn.onClick = [this] { activeFG = 1; updateTabVisibility(); content.repaint(); };

    setupLayer(pri, "pri", true);
    setupLayer(sec, "sec", false);

    makeKnob(auxDelay, "auxDelay");
    makeKnob(auxA, "auxA");
    makeKnob(auxH, "auxH");
    makeKnob(auxD, "auxD");
    makeKnob(auxS, "auxS");
    makeKnob(auxR, "auxR");
    makeKnob(auxAmt, "auxAmt");

    setupCordMatrix();
    setupFGEditor(fg1Rows, "fg1_");
    setupFGEditor(fg2Rows, "fg2_");

    // Setup v0.6.0 Dual Digital FX (A/B) widgets
    for (int i = 0; i < (int)up94::DualEffects::FXAType::Count; ++i)
        fxATypeBox.addItem(up94::DualEffects::fxAName(i), i + 1);
    for (int i = 0; i < (int)up94::DualEffects::FXBType::Count; ++i)
        fxBTypeBox.addItem(up94::DualEffects::fxBName(i), i + 1);
    content.addChildComponent(fxATypeBox);
    content.addChildComponent(fxBTypeBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "fxAType", fxATypeBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "fxBType", fxBTypeBox));

    auto makeFXKnob = [this, &apvts](juce::Slider& s, const char* id) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 16);
        content.addChildComponent(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s));
    };
    makeFXKnob(fxAMix,   "fxAMix");
    makeFXKnob(fxAParam, "fxAParam");
    makeFXKnob(fxAFb,    "fxAFb");
    makeFXKnob(fxBMix,   "fxBMix");
    makeFXKnob(fxBParam, "fxBParam");
    makeFXKnob(fxBFb,    "fxBFb");

    fxBtoA.setSliderStyle(juce::Slider::LinearHorizontal);
    fxBtoA.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 22);
    content.addChildComponent(fxBtoA);
    sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "fxBtoA", fxBtoA));

    // Setup v0.6.1 Preset Library widgets
    presetNameEdit.setTextToShowWhenEmpty("Enter preset name...", juce::Colour(0xff77808a));
    presetNameEdit.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff141618));
    presetNameEdit.setColour(juce::TextEditor::textColourId, juce::Colour(0xffeef1f4));
    presetNameEdit.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff3a4048));
    presetNameEdit.setFont(juce::FontOptions(13.0f));
    content.addChildComponent(presetNameEdit);

    content.addChildComponent(presetSaveBtn);
    content.addChildComponent(presetLoadBtn);
    content.addChildComponent(presetDeleteBtn);
    content.addChildComponent(presetRefreshBtn);
    content.addChildComponent(presetOpenDirBtn);
    presetCopyWavsBtn.setToggleState(true, juce::dontSendNotification);
    content.addChildComponent(presetCopyWavsBtn);

    presetListBox.setModel(&presetListModel);
    presetListBox.setRowHeight(24);
    presetListBox.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff111316));
    presetListBox.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff333840));
    presetListBox.setOutlineThickness(1);
    content.addChildComponent(presetListBox);

    presetStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9aa1aa));
    presetStatusLabel.setFont(juce::FontOptions(11.0f));
    presetStatusLabel.setText("Library: " + PresetManager::getPresetsDir().getFullPathName(), juce::dontSendNotification);
    content.addChildComponent(presetStatusLabel);

    presetSaveBtn.onClick    = [this] { saveCurrentPreset(); };
    presetLoadBtn.onClick    = [this] { loadSelectedPreset(); };
    presetDeleteBtn.onClick  = [this] { deleteSelectedPreset(); };
    presetRefreshBtn.onClick = [this] { refreshPresetList(); };
    presetOpenDirBtn.onClick = [] { PresetManager::ensureFoldersExist(); PresetManager::getPresetsDir().revealToUser(); };

    // Setup v0.7.0 5-Waveform LFO widgets
    for (int i = 0; i < up94::LFO::kNumShapes; ++i) {
        lfo1ShapeBox.addItem(up94::LFO::shapeName(i), i + 1);
        lfo2ShapeBox.addItem(up94::LFO::shapeName(i), i + 1);
    }
    lfo1ShapeBox.onChange = [this] { content.repaint(); };
    lfo2ShapeBox.onChange = [this] { content.repaint(); };
    content.addChildComponent(lfo1ShapeBox);
    content.addChildComponent(lfo2ShapeBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "lfo1Shape", lfo1ShapeBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "lfo2Shape", lfo2ShapeBox));

    auto makeLFOKnob = [this, &apvts](juce::Slider& s, const char* id) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 16);
        content.addChildComponent(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s));
    };
    makeLFOKnob(lfo1RateEdit, "lfo1Rate");
    makeLFOKnob(lfo1Delay,    "lfo1Delay");
    makeLFOKnob(lfo1Var,      "lfo1Var");
    makeLFOKnob(lfo1Amt,      "lfo1Amt");
    makeLFOKnob(lfo2RateEdit, "lfo2Rate");
    makeLFOKnob(lfo2Delay,    "lfo2Delay");
    makeLFOKnob(lfo2Var,      "lfo2Var");
    makeLFOKnob(lfo2Amt,      "lfo2Amt");

    // Setup v0.9.5 Per-Layer Sample Controls
    auto setupSmp = [this, &apvts](SampleCtrlWidgets& sw, const juce::String& pfx) {
        auto mk = [this, &apvts](juce::Slider& s, const juce::String& id) {
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 16);
            content.addChildComponent(s);
            sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s));
        };
        mk(sw.start,  pfx + "Start");
        mk(sw.trans,  pfx + "Trans");
        mk(sw.coarse, pfx + "Coarse");
        mk(sw.fine,   pfx + "Fine");
        mk(sw.dblDet, pfx + "DblDet");
        mk(sw.pan,    pfx + "Pan");
        sw.dblDet.textFromValueFunction = [](double v) {
            const int iv = static_cast<int>(std::round(v));
            return iv <= 0 ? juce::String("Off") : juce::String(iv).paddedLeft('0', 2);
        };
        sw.dblDet.updateText();
        sw.coarse.textFromValueFunction = [](double v) {
            const int iv = static_cast<int>(std::round(v));
            return (iv >= 0 ? "+" : "-") + juce::String(std::abs(iv)).paddedLeft('0', 2);
        };
        sw.coarse.updateText();
        sw.fine.textFromValueFunction = [](double v) {
            const int iv = static_cast<int>(std::round(v));
            return (iv >= 0 ? "+" : "-") + juce::String(std::abs(iv)).paddedLeft('0', 2);
        };
        sw.fine.updateText();
        content.addChildComponent(sw.loopBtn);
        content.addChildComponent(sw.revBtn);
        content.addChildComponent(sw.nonTransBtn);
        buttonAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, pfx + "Loop",     sw.loopBtn));
        buttonAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, pfx + "SmpRev",   sw.revBtn));
        buttonAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, pfx + "NonTrans", sw.nonTransBtn));
    };
    setupSmp(priSmp, "pri");
    setupSmp(secSmp, "sec");

    // v1.2.10 EXB preset selectors & Auto-Tune pitch remap toggles
    content.addAndMakeVisible(priExbBox);
    content.addAndMakeVisible(secExbBox);
    content.addAndMakeVisible(priAutoTuneBtn);
    content.addAndMakeVisible(secAutoTuneBtn);
    priAutoTuneBtn.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff76f51b));
    secAutoTuneBtn.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff5cc9f5));
    priExbBox.onChange = [this] {
        const int idx = priExbBox.getSelectedId() - 1;
        if (idx >= 0 && processor.isPrimaryExb()) {
            processor.setPrimaryExbPreset(idx);
            pri.fileLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
            content.repaint();
        }
    };
    secExbBox.onChange = [this] {
        const int idx = secExbBox.getSelectedId() - 1;
        if (idx >= 0 && processor.isSecondaryExb()) {
            processor.setSecondaryExbPreset(idx);
            sec.fileLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
            content.repaint();
        }
    };
    priAutoTuneBtn.onClick = [this] {
        processor.setPrimaryAutoRemap(priAutoTuneBtn.getToggleState());
        pri.fileLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
        content.repaint();
    };
    secAutoTuneBtn.onClick = [this] {
        processor.setSecondaryAutoRemap(secAutoTuneBtn.getToggleState());
        sec.fileLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
        content.repaint();
    };
    syncExbControls();

    // Setup v0.9.6 VOICE tab: Portamento
    auto mkPortKnob = [this, &apvts](juce::Slider& s, const juce::String& id) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 16);
        content.addChildComponent(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s));
        s.textFromValueFunction = [](double v) {
            const int iv = static_cast<int>(std::round(v));
            return iv <= 0 ? juce::String("Off") : juce::String(iv).paddedLeft('0', 3);
        };
        s.updateText();
    };
    mkPortKnob(priPortRate, "priPortRate");
    mkPortKnob(secPortRate, "secPortRate");

    juce::StringArray pShapes { "Lin", "Ex1", "Ex2", "Ex3", "Ex4", "Ex5", "Ex6", "Ex7", "Ex8" };
    for (int i = 0; i < pShapes.size(); ++i) {
        priPortShapeBox.addItem(pShapes[i], i + 1);
        secPortShapeBox.addItem(pShapes[i], i + 1);
    }
    juce::StringArray pModes { "Mono (1 key)", "Poly 2 keys", "Poly 3 keys", "Poly 4 keys", "Poly 5 keys" };
    for (int i = 0; i < pModes.size(); ++i)
        portModeBox.addItem(pModes[i], i + 1);

    content.addChildComponent(priPortShapeBox);
    content.addChildComponent(secPortShapeBox);
    content.addChildComponent(portModeBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "priPortShape", priPortShapeBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "secPortShape", secPortShapeBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "portMode",     portModeBox));
    priPortShapeBox.onChange = [this] { content.repaint(); };
    secPortShapeBox.onChange = [this] { content.repaint(); };

    // Setup v0.9.7 VOICE tab: Crossfade / Cross-Switch
    xfadeModeBox.addItem("Off", 1);
    xfadeModeBox.addItem("X-Fade", 2);
    xfadeModeBox.addItem("X-Switch", 3);
    xfadeDirBox.addItem("Pri -> Sec", 1);
    xfadeDirBox.addItem("Sec -> Pri", 2);
    content.addChildComponent(xfadeModeBox);
    content.addChildComponent(xfadeDirBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "xfadeMode", xfadeModeBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "xfadeDir",  xfadeDirBox));
    xfadeModeBox.onChange = [this] { content.repaint(); };
    xfadeDirBox.onChange  = [this] { content.repaint(); };

    auto mkXfKnob = [this, &apvts](juce::Slider& s, const juce::String& id, bool isNote = false) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 16);
        content.addChildComponent(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s));
        if (isNote) {
            s.textFromValueFunction = [](double v) {
                static const char* kNotes[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
                const int n = std::clamp(static_cast<int>(std::round(v)), 0, 127);
                const int oct = (n / 12) - 2;
                return juce::String(n).paddedLeft('0', 3) + " (" + kNotes[n % 12] + juce::String(oct) + ")";
            };
        } else {
            s.textFromValueFunction = [](double v) {
                return juce::String(static_cast<int>(std::round(v))).paddedLeft('0', 3);
            };
        }
        s.onValueChange = [this] { content.repaint(); };
        s.updateText();
    };
    mkXfKnob(xfadeBal, "xfadeBal");
    mkXfKnob(xfadeAmt, "xfadeAmt");
    mkXfKnob(xswPoint, "xswPoint", true);

    // Setup v0.9.12 CTRL tab: Pitch Bend, Pressure, MIDI A-D Amounts, Footswitches, Velocity Curve
    auto mkCtrlKnob = [this, &apvts](juce::Slider& s, const juce::String& id, bool isPB = false) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe8eef2));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0x44ffffff));
        content.addChildComponent(s);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s));
        // Assign textFromValueFunction AFTER SliderAttachment so it is not overwritten
        if (isPB) {
            s.textFromValueFunction = [](double v) {
                const int iv = juce::roundToInt(v);
                return (iv < 0) ? juce::String("Global") : juce::String("+/-") + juce::String(iv) + " st";
            };
        } else {
            s.textFromValueFunction = [](double v) {
                const int iv = juce::roundToInt(v);
                return (iv > 0 ? "+" : "") + juce::String(iv);
            };
        }
        s.updateText();
    };
    mkCtrlKnob(pbRangeKnob,  "pbRange",  true);
    mkCtrlKnob(pressAmtKnob, "pressAmt", false);
    mkCtrlKnob(midiAAmtKnob, "midiAAmt", false);
    mkCtrlKnob(midiBAmtKnob, "midiBAmt", false);
    mkCtrlKnob(midiCAmtKnob, "midiCAmt", false);
    mkCtrlKnob(midiDAmtKnob, "midiDAmt", false);

    auto setupFsBox = [this, &apvts](juce::ComboBox& b, const juce::String& id) {
        b.addItem("Off", 1);
        b.addItem("Sustain (Both)", 2);
        b.addItem("Sustain (Pri)", 3);
        b.addItem("Sustain (Sec)", 4);
        b.addItem("Alt Vol Env (Both)", 5);
        b.addItem("Alt Vol Env (Pri)", 6);
        b.addItem("Alt Vol Env (Sec)", 7);
        b.addItem("Alt Vol Rel (Both)", 8);
        b.addItem("Alt Vol Rel (Pri)", 9);
        b.addItem("Alt Vol Rel (Sec)", 10);
        b.addItem("Cross-Switch", 11);
        b.addItem("Portamento (Both)", 12);
        b.addItem("Portamento (Pri)", 13);
        b.addItem("Portamento (Sec)", 14);
        content.addChildComponent(b);
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, id, b));
    };
    setupFsBox(fs1DestBox, "fs1Dest");
    setupFsBox(fs2DestBox, "fs2Dest");
    setupFsBox(fs3DestBox, "fs3Dest");

    velCurveBox.addItem("Off", 1);
    velCurveBox.addItem("Global", 2);
    velCurveBox.addItem("Curve 1", 3);
    velCurveBox.addItem("Curve 2", 4);
    velCurveBox.addItem("Curve 3", 5);
    velCurveBox.addItem("Curve 4", 6);
    content.addChildComponent(velCurveBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "velCurve", velCurveBox));
    velCurveBox.onChange = [this] { content.repaint(); };

    updateTabVisibility();

    // Lay out all child widgets at fixed base coordinates inside `content`
    tabLayersBtn.setBounds (28,  70, 48, 22);
    tabSamplesBtn.setBounds(78,  70, 56, 22);
    tabVoiceBtn.setBounds  (136, 70, 44, 22);
    tabCtrlBtn.setBounds   (182, 70, 38, 22);
    tabLFOsBtn.setBounds   (222, 70, 36, 22);
    tabFGBtn.setBounds     (260, 70, 30, 22);
    tabCordsBtn.setBounds  (292, 70, 48, 22);
    tabFXBtn.setBounds     (342, 70, 28, 22);
    tabScopesBtn.setBounds (372, 70, 48, 22);
    tabPresetsBtn.setBounds(422, 70, 56, 22);
    tabVoiceBtn.setButtonText("VOICE");
    tabCtrlBtn.setButtonText("CTRL");
    tabLFOsBtn.setButtonText("LFOs");
    tabFGBtn.setButtonText("FGs");
    tabSamplesBtn.setButtonText("SAMPLES");
    tabCordsBtn.setButtonText("MATRIX");
    tabFXBtn.setButtonText("FX");
    tabScopesBtn.setButtonText("SCOPES");
    tabPresetsBtn.setButtonText("PRESETS");

    // CTRL tab layout (Expression & Pre-Mod Scalers + Footswitch Control & Velocity Curve)
    pbRangeKnob.setBounds (56,  188, 92, 92);
    pressAmtKnob.setBounds(196, 188, 92, 92);
    midiAAmtKnob.setBounds(376, 188, 90, 90);
    midiBAmtKnob.setBounds(496, 188, 90, 90);
    midiCAmtKnob.setBounds(616, 188, 90, 90);
    midiDAmtKnob.setBounds(736, 188, 90, 90);

    fs1DestBox.setBounds (136, 408, 210, 26);
    fs2DestBox.setBounds (136, 446, 210, 26);
    fs3DestBox.setBounds (136, 484, 210, 26);

    velCurveBox.setBounds(438, 408, 128, 26);

    // VOICE tab layout (Portamento + Crossfade / Cross-Switch)
    priPortRate.setBounds    (46,  188, 92, 92);
    priPortShapeBox.setBounds(152, 198, 108, 28);
    secPortRate.setBounds    (340, 188, 92, 92);
    secPortShapeBox.setBounds(446, 198, 108, 28);
    portModeBox.setBounds    (640, 198, 210, 28);

    xfadeModeBox.setBounds(46,  426, 126, 28);
    xfadeDirBox.setBounds (46,  482, 126, 28);
    xfadeBal.setBounds    (200, 424, 90,  86);
    xfadeAmt.setBounds    (306, 424, 90,  86);
    xswPoint.setBounds    (412, 424, 90,  86);

    // SMP tab layout (Primary top card, Secondary bottom card)
    auto laySmp = [](SampleCtrlWidgets& sw, int yTop) {
        sw.start.setBounds (36,  yTop + 66, 80, 86);
        sw.trans.setBounds (122, yTop + 66, 80, 86);
        sw.coarse.setBounds(208, yTop + 66, 80, 86);
        sw.fine.setBounds  (294, yTop + 66, 80, 86);
        sw.dblDet.setBounds(380, yTop + 66, 80, 86);
        sw.pan.setBounds   (466, yTop + 66, 80, 86);
        sw.loopBtn.setBounds    (564, yTop + 72, 86, 26);
        sw.revBtn.setBounds     (656, yTop + 72, 100, 26);
        sw.nonTransBtn.setBounds(762, yTop + 72, 106, 26);
    };
    laySmp(priSmp, 110);
    laySmp(secSmp, 304);
    priExbBox.setBounds(118, 514, 214, 24);
    priAutoTuneBtn.setBounds(338, 514, 102, 24);
    secExbBox.setBounds(546, 514, 214, 24);
    secAutoTuneBtn.setBounds(766, 514, 102, 24);

    // LFOs tab layout
    lfo1ShapeBox.setBounds(48, 174, 180, 28);
    lfo1RateEdit.setBounds(48, 304, 84, 84);
    lfo1Delay.setBounds(146, 304, 84, 84);
    lfo1Var.setBounds(244, 304, 84, 84);
    lfo1Amt.setBounds(342, 304, 84, 84);

    lfo2ShapeBox.setBounds(486, 174, 180, 28);
    lfo2RateEdit.setBounds(486, 304, 84, 84);
    lfo2Delay.setBounds(584, 304, 84, 84);
    lfo2Var.setBounds(682, 304, 84, 84);
    lfo2Amt.setBounds(780, 304, 84, 84);

    // PRESETS tab layout
    presetNameEdit.setBounds(38, 152, 250, 26);
    presetSaveBtn.setBounds(296, 152, 74, 26);
    presetLoadBtn.setBounds(376, 152, 74, 26);
    presetDeleteBtn.setBounds(456, 152, 74, 26);
    presetRefreshBtn.setBounds(536, 152, 78, 26);
    presetOpenDirBtn.setBounds(620, 152, 82, 26);
    presetCopyWavsBtn.setBounds(710, 152, 118, 26);
    presetListBox.setBounds(38, 192, 824, 314);
    presetStatusLabel.setBounds(38, 514, 824, 24);
    liveScopes.setBounds(20, 110, 860, 446);

    // FX A/B panel layout
    fxATypeBox.setBounds(48, 166, 240, 28);
    fxAMix.setBounds(58, 238, 92, 88);
    fxAParam.setBounds(184, 238, 92, 88);
    fxAFb.setBounds(310, 238, 92, 88);

    fxBTypeBox.setBounds(486, 166, 240, 28);
    fxBMix.setBounds(496, 238, 92, 88);
    fxBParam.setBounds(622, 238, 92, 88);
    fxBFb.setBounds(748, 238, 92, 88);

    fxBtoA.setBounds(210, 466, 360, 28);

    fg1Btn.setBounds(30, 120, 68, 26);
    fg2Btn.setBounds(104, 120, 68, 26);

    mixSlider.setBounds(496, 30, 64, 60);
    driveSlider.setBounds(568, 30, 64, 60);
    lfo1Slider.setBounds(640, 30, 64, 60);
    lfo2Slider.setBounds(712, 30, 64, 60);
    gainSlider.setBounds(784, 30, 64, 60);

    layoutLayer(pri, 110);
    layoutLayer(sec, 276);

    auxDelay.setBounds(30, 488, 72, 62);
    auxA.setBounds(116, 488, 72, 62);
    auxH.setBounds(202, 488, 72, 62);
    auxD.setBounds(288, 488, 72, 62);
    auxS.setBounds(374, 488, 72, 62);
    auxR.setBounds(460, 488, 72, 62);
    auxAmt.setBounds(546, 488, 72, 62);

    for (int i = 0; i < 10; ++i) {
        const int y = 164 + i * 38;
        noteOnRows[i].srcBox.setBounds(32, y, 120, 26);
        noteOnRows[i].dstBox.setBounds(158, y, 120, 26);
        noteOnRows[i].amtSlider.setBounds(284, y, 144, 26);

        realtimeRows[i].srcBox.setBounds(472, y, 120, 26);
        realtimeRows[i].dstBox.setBounds(598, y, 120, 26);
        realtimeRows[i].amtSlider.setBounds(724, y, 144, 26);
    }

    layoutFGRows(fg1Rows);
    layoutFGRows(fg2Rows);

    // Resizable window with bottom-right drag handle & locked hardware aspect ratio
    setResizable(true, true);
    setResizeLimits(630, 416, 1800, 1188);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setSize(kBaseWidth, kBaseHeight);
}

UltraProteusAudioProcessorEditor::~UltraProteusAudioProcessorEditor() {
    stopTimer();
    content.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void UltraProteusAudioProcessorEditor::timerCallback() {
    if (activeTab == 3)
        liveScopes.repaint();
}

void UltraProteusAudioProcessorEditor::setupLayer(LayerWidgets& lw, const juce::String& prefix, bool isPrimary) {
    auto& apvts = processor.getAPVTS();
    const auto& cubes = processor.getCubeLibrary().getCubes();
    for (int i = 0; i < static_cast<int>(cubes.size()); ++i)
        lw.cubeBox.addItem(cubes[i].name, i + 1);
    lw.cubeBox.onChange = [this] { content.repaint(); };
    content.addAndMakeVisible(lw.cubeBox);
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, prefix + "Cube", lw.cubeBox));

    content.addAndMakeVisible(lw.revBtn);
    buttonAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, prefix + "Reverse", lw.revBtn));

    lw.loadBtn.setButtonText(isPrimary ? "LOAD WAV/SFZ/EXB" : "LOAD WAV/SFZ/EXB");
    content.addAndMakeVisible(lw.loadBtn);
    content.addAndMakeVisible(lw.clearBtn);
    lw.fileLabel.setText(isPrimary ? processor.getPrimarySampleName() : processor.getSecondarySampleName(),
                         juce::dontSendNotification);
    lw.fileLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcfd4da));
    lw.fileLabel.setFont(juce::FontOptions(11.5f));
    content.addAndMakeVisible(lw.fileLabel);

    lw.loadBtn.onClick = [this, &lw, isPrimary] {
        auto title = isPrimary ? "Select Primary WAV, SFZ, or Emulator X EXB" : "Select Secondary WAV, SFZ, or Emulator X EXB";
        auto chooser = std::make_shared<juce::FileChooser>(title, juce::File{}, "*.wav;*.sfz;*.exb");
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
                syncExbControls();
                content.repaint();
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
        syncExbControls();
        content.repaint();
    };

    auto makeKnob = [this, &apvts](juce::Slider& s, const juce::String& paramId) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 15);
        content.addAndMakeVisible(s);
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

        auto& nr = noteOnRows[i];
        for (int s = 0; s < (int)up94::NoteOnSource::Count; ++s)
            nr.srcBox.addItem(up94::ModMatrix::noteOnSourceName(s), s + 1);
        for (int d = 0; d < (int)up94::NoteOnDest::Count; ++d)
            nr.dstBox.addItem(up94::ModMatrix::noteOnDestName(d), d + 1);
        nr.amtSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        nr.amtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
        content.addChildComponent(nr.srcBox);
        content.addChildComponent(nr.dstBox);
        content.addChildComponent(nr.amtSlider);
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "nSrc" + idx, nr.srcBox));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "nDst" + idx, nr.dstBox));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nAmt" + idx, nr.amtSlider));

        auto& rr = realtimeRows[i];
        for (int s = 0; s < (int)up94::RealtimeSource::Count; ++s)
            rr.srcBox.addItem(up94::ModMatrix::realtimeSourceName(s), s + 1);
        for (int d = 0; d < (int)up94::RealtimeDest::Count; ++d)
            rr.dstBox.addItem(up94::ModMatrix::realtimeDestName(d), d + 1);
        rr.amtSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        rr.amtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
        content.addChildComponent(rr.srcBox);
        content.addChildComponent(rr.dstBox);
        content.addChildComponent(rr.amtSlider);
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rSrc" + idx, rr.srcBox));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rDst" + idx, rr.dstBox));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rAmt" + idx, rr.amtSlider));
    }
}

void UltraProteusAudioProcessorEditor::setupFGEditor(std::array<FGRow, 8>& rows, const juce::String& pfx) {
    auto& apvts = processor.getAPVTS();

    for (int s = 0; s < 8; ++s) {
        const juce::String k = pfx + juce::String(s);
        auto& r = rows[s];

        for (int i = 0; i < 4; ++i)  r.typeBox.addItem(up94::FunctionGenerator::levelTypeName(i), i + 1);
        for (int i = 0; i < 63; ++i) r.shapeBox.addItem(up94::FunctionGenerator::shapeName(i), i + 1);
        for (int i = 0; i < 16; ++i) r.condBox.addItem(up94::FunctionGenerator::condJumpName(i), i + 1);
        for (int i = 0; i < 8; ++i)  r.destBox.addItem("Seg " + juce::String(i), i + 1);

        r.lvlSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        r.lvlSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 38, 20);
        r.msSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        r.msSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
        r.cvalSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        r.cvalSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 38, 20);

        content.addChildComponent(r.typeBox);
        content.addChildComponent(r.lvlSlider);
        content.addChildComponent(r.msSlider);
        content.addChildComponent(r.shapeBox);
        content.addChildComponent(r.condBox);
        content.addChildComponent(r.cvalSlider);
        content.addChildComponent(r.destBox);

        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, k + "Typ", r.typeBox));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, k + "Lvl", r.lvlSlider));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, k + "Ms",  r.msSlider));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, k + "Shp", r.shapeBox));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, k + "Cnd", r.condBox));
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, k + "Cvl", r.cvalSlider));
        comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, k + "Dst", r.destBox));
    }
}

void UltraProteusAudioProcessorEditor::syncExbControls() {
    auto fillBox = [](juce::ComboBox& box, const std::vector<up94::ExbPresetInfo>& presets, int selIdx) {
        box.clear(juce::dontSendNotification);
        for (const auto& p : presets) {
            box.addItem(juce::String(p.index) + ": " + juce::String(p.name)
                        + " (" + juce::String(p.totalZones) + "z)", p.index + 1);
        }
        if (!presets.empty())
            box.setSelectedId(selIdx + 1, juce::dontSendNotification);
    };
    const juce::String pPath = processor.getPrimarySamplePath();
    if (pPath != lastPriExbPath || (processor.isPrimaryExb() && priExbBox.getNumItems() == 0)) {
        lastPriExbPath = pPath;
        fillBox(priExbBox, processor.getPrimaryExbPresets(), processor.getPrimaryExbPresetIndex());
    }
    const juce::String sPath = processor.getSecondarySamplePath();
    if (sPath != lastSecExbPath || (processor.isSecondaryExb() && secExbBox.getNumItems() == 0)) {
        lastSecExbPath = sPath;
        fillBox(secExbBox, processor.getSecondaryExbPresets(), processor.getSecondaryExbPresetIndex());
    }
    priAutoTuneBtn.setToggleState(processor.getPrimaryAutoRemap(), juce::dontSendNotification);
    secAutoTuneBtn.setToggleState(processor.getSecondaryAutoRemap(), juce::dontSendNotification);
    updateTabVisibility();
}

void UltraProteusAudioProcessorEditor::updateTabVisibility() {
    const bool showLayers = (activeTab == 0);
    const bool showCords  = (activeTab == 1);
    const bool showFG     = (activeTab == 2);
    const bool showScopes = (activeTab == 3);
    const bool showFX      = (activeTab == 4);
    const bool showPresets = (activeTab == 5);
    const bool showLFOs    = (activeTab == 6);
    const bool showSmp     = (activeTab == 7);
    const bool showVoice   = (activeTab == 8);
    const bool showCtrl    = (activeTab == 9);
    pbRangeKnob.setVisible(showCtrl);
    pressAmtKnob.setVisible(showCtrl);
    midiAAmtKnob.setVisible(showCtrl);
    midiBAmtKnob.setVisible(showCtrl);
    midiCAmtKnob.setVisible(showCtrl);
    midiDAmtKnob.setVisible(showCtrl);
    fs1DestBox.setVisible(showCtrl);
    fs2DestBox.setVisible(showCtrl);
    fs3DestBox.setVisible(showCtrl);
    velCurveBox.setVisible(showCtrl);
    priPortRate.setVisible(showVoice);
    secPortRate.setVisible(showVoice);
    priPortShapeBox.setVisible(showVoice);
    secPortShapeBox.setVisible(showVoice);
    portModeBox.setVisible(showVoice);
    xfadeModeBox.setVisible(showVoice);
    xfadeDirBox.setVisible(showVoice);
    xfadeBal.setVisible(showVoice);
    xfadeAmt.setVisible(showVoice);
    xswPoint.setVisible(showVoice);
    auto setSmpVis = [](SampleCtrlWidgets& sw, bool v) {
        sw.start.setVisible(v); sw.trans.setVisible(v); sw.coarse.setVisible(v);
        sw.fine.setVisible(v);  sw.dblDet.setVisible(v); sw.pan.setVisible(v);
        sw.loopBtn.setVisible(v); sw.revBtn.setVisible(v); sw.nonTransBtn.setVisible(v);
    };
    setSmpVis(priSmp, showSmp);
    setSmpVis(secSmp, showSmp);
    priExbBox.setVisible(showSmp && processor.isPrimaryExb());
    priAutoTuneBtn.setVisible(showSmp && processor.isPrimaryExb());
    secExbBox.setVisible(showSmp && processor.isSecondaryExb());
    secAutoTuneBtn.setVisible(showSmp && processor.isSecondaryExb());
    lfo1ShapeBox.setVisible(showLFOs); lfo2ShapeBox.setVisible(showLFOs);
    lfo1RateEdit.setVisible(showLFOs); lfo1Delay.setVisible(showLFOs); lfo1Var.setVisible(showLFOs); lfo1Amt.setVisible(showLFOs);
    lfo2RateEdit.setVisible(showLFOs); lfo2Delay.setVisible(showLFOs); lfo2Var.setVisible(showLFOs); lfo2Amt.setVisible(showLFOs);
    presetNameEdit.setVisible(showPresets);
    presetSaveBtn.setVisible(showPresets);
    presetLoadBtn.setVisible(showPresets);
    presetDeleteBtn.setVisible(showPresets);
    presetRefreshBtn.setVisible(showPresets);
    presetOpenDirBtn.setVisible(showPresets);
    presetCopyWavsBtn.setVisible(showPresets);
    presetListBox.setVisible(showPresets);
    presetStatusLabel.setVisible(showPresets);
    liveScopes.setVisible(showScopes);
    fxATypeBox.setVisible(showFX); fxAMix.setVisible(showFX); fxAParam.setVisible(showFX); fxAFb.setVisible(showFX);
    fxBTypeBox.setVisible(showFX); fxBMix.setVisible(showFX); fxBParam.setVisible(showFX); fxBFb.setVisible(showFX);
    fxBtoA.setVisible(showFX);
    if (showScopes) startTimerHz(30);
    else            stopTimer();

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

    fg1Btn.setVisible(showFG);
    fg2Btn.setVisible(showFG);
    auto setFGRowsVis = [](std::array<FGRow, 8>& rows, bool v) {
        for (int s = 0; s < 8; ++s) {
            rows[s].typeBox.setVisible(v);
            rows[s].lvlSlider.setVisible(v);
            rows[s].msSlider.setVisible(v);
            rows[s].shapeBox.setVisible(v);
            rows[s].condBox.setVisible(v);
            rows[s].cvalSlider.setVisible(v);
            rows[s].destBox.setVisible(v);
        }
    };
    setFGRowsVis(fg1Rows, showFG && activeFG == 0);
    setFGRowsVis(fg2Rows, showFG && activeFG == 1);

    auto styleTab = [](juce::TextButton& b, bool on) {
        b.setColour(juce::TextButton::buttonColourId,  on ? juce::Colour(0xff285c14) : juce::Colour(0xff1e2024));
        b.setColour(juce::TextButton::textColourOffId, on ? juce::Colour(0xff84fa22) : juce::Colour(0xffcfd4da));
    };
    styleTab(tabLayersBtn, showLayers);
    styleTab(tabCordsBtn,  showCords);
    styleTab(tabFGBtn,     showFG);
    styleTab(tabScopesBtn, showScopes);
    styleTab(tabFXBtn,      showFX);
    styleTab(tabPresetsBtn, showPresets);
    styleTab(tabLFOsBtn,    showLFOs);
    styleTab(tabSamplesBtn, showSmp);
    styleTab(tabVoiceBtn,   showVoice);
    styleTab(tabCtrlBtn,    showCtrl);
    styleTab(fg1Btn, activeFG == 0);
    styleTab(fg2Btn, activeFG == 1);
}

void UltraProteusAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff111214));
}

void UltraProteusAudioProcessorEditor::paintFaceplate(juce::Graphics& g) {
    // 1. Brushed black anodized rack faceplate + crimson red top bar + screws
    UltraProLookAndFeel::drawRackFaceplate(g, kBaseWidth, kBaseHeight);

    // 2. Hardware-style UltraPro Wordmark (crimson "Ultra" + silver "Pro" + red overline)
    g.setColour(juce::Colour(0xffd02b22));
    g.fillRect(28, 18, 152, 2);
    g.setFont(juce::FontOptions(28.0f, juce::Font::bold | juce::Font::italic));
    g.setColour(juce::Colour(0xffd82d23));
    g.drawText("Ultra", 28, 20, 76, 32, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffeef1f4));
    g.drawText("Pro", 98, 20, 62, 32, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff9aa1aa));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("Z-PLANE v1.2.10  //  OPEN SOURCE", 28, 50, 180, 12, juce::Justification::centredLeft);

    // 3. Authentic Recessed 16x2 Backlit Lime-Green LCD in Center of Header
    const int priIdx = static_cast<int>(processor.getAPVTS().getRawParameterValue("priCube")->load());
    const auto* priCube = processor.getCubeLibrary().getCube(priIdx);
    const juce::String line1 = juce::String("C01 ") + (activeTab == 0 ? "DUAL LAYER  " : (activeTab == 1 ? "MOD-MATRIX  " : (activeTab == 2 ? (activeFG == 0 ? "FUNC GEN 1  " : "FUNC GEN 2  ") : (activeTab == 3 ? "LIVE SCOPES " : (activeTab == 4 ? "DUAL FX A/B " : (activeTab == 5 ? "PRESETS     " : (activeTab == 6 ? "LFO ENGINE  " : (activeTab == 7 ? "SAMPLE CTRL " : (activeTab == 8 ? "VOICE / PORT" : "CONTROLLERS ")))))))));
    const juce::String activePName = processor.getPresetManager().getCurrentPresetName();
    const juce::String line2 = activePName.isNotEmpty()
        ? activePName
        : ((priCube != nullptr) ? juce::String(priCube->name) : "U01 Init");
    UltraProLookAndFeel::drawGreenLCD(g, juce::Rectangle<float>(214.0f, 15.0f, 266.0f, 52.0f), line1, line2);

    // 4. Classic right-edge E-mu blue stripes accent
    g.setColour(juce::Colour(0xff2366b8));
    g.fillRect(kBaseWidth - 28, 24, 14, 3);
    g.fillRect(kBaseWidth - 28, 30, 14, 3);
    g.fillRect(kBaseWidth - 28, 36, 14, 3);

    // 5. Master knob labels
    g.setColour(juce::Colour(0xffdfe3e8));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    const char* mLabels[] = { "MIX", "DRIVE", "LFO 1", "LFO 2", "VOLUME" };
    for (int i = 0; i < 5; ++i)
        g.drawText(mLabels[i], 496 + i * 72, 14, 64, 14, juce::Justification::centred);

    // Subtle divider below header
    g.setColour(juce::Colour(0xff0b0c0d));
    g.drawHorizontalLine(98, 18.0f, 882.0f);
    g.setColour(juce::Colour(0x22ffffff));
    g.drawHorizontalLine(99, 18.0f, 882.0f);

    auto drawPanel = [&](float x, float y, float w, float h) {
        g.setColour(juce::Colour(0x66000000));
        g.fillRoundedRectangle(x, y, w, h, 5.0f);
        g.setColour(juce::Colour(0xff2e3238));
        g.drawRoundedRectangle(x, y, w, h, 5.0f, 1.0f);
    };

    if (activeTab == 0) {
        auto drawLayerCard = [&](int yTop, const char* title) {
            drawPanel(20.0f, static_cast<float>(yTop), 860.0f, 154.0f);
            g.setColour(juce::Colour(0xffd82d23));
            g.fillRect(30, yTop + 9, 4, 16);
            g.setColour(juce::Colour(0xffeef1f4));
            g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            g.drawText(title, 40, yTop + 6, 140, 22, juce::Justification::centredLeft);

            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            const char* fLabels[] = { "TONE*", "FREQ*", "MORPH", "XFORM2*", "LEVEL*" };
            for (int i = 0; i < 5; ++i) {
                g.setColour(i == 2 ? juce::Colour(0xff76f51b) : juce::Colour(0xffd4d9df));
                g.drawText(fLabels[i], 30 + i * 82, yTop + 56, 72, 14, juce::Justification::centred);
            }

            g.setColour(juce::Colour(0xff7ec8e3));
            g.drawText("ALT VOL AHDSR (00-99)", 462, yTop + 38, 396, 14, juce::Justification::centredLeft);

            const char* eLabels[] = { "ATK", "HOLD", "DEC", "SUS", "REL" };
            g.setColour(juce::Colour(0xffd4d9df));
            for (int i = 0; i < 5; ++i)
                g.drawText(eLabels[i], 462 + i * 80, yTop + 56, 72, 14, juce::Justification::centred);
        };

        drawLayerCard(110, "PRIMARY LAYER");
        drawLayerCard(276, "SECONDARY LAYER");

        drawPanel(20.0f, 442.0f, 860.0f, 114.0f);
        g.setColour(juce::Colour(0xff2366b8));
        g.fillRect(30, 451, 4, 15);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("AUX DAHDSR  (ASSIGN VIA MODULATION MATRIX)", 40, 448, 420, 20, juce::Justification::centredLeft);

        const char* aLabels[] = { "DELAY", "ATK", "HOLD", "DEC", "SUS", "REL", "AMT" };
        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        for (int i = 0; i < 7; ++i)
            g.drawText(aLabels[i], 30 + i * 86, 472, 72, 14, juce::Justification::centred);
    } else if (activeTab == 1) {
        drawPanel(20.0f, 110.0f, 422.0f, 446.0f);
        drawPanel(458.0f, 110.0f, 422.0f, 446.0f);

        g.setColour(juce::Colour(0xff7ec8e3));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("NOTE-ON MOD-MATRIX (10)", 32, 120, 390, 20, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff76f51b));
        g.drawText("REALTIME MOD-MATRIX (10)", 472, 120, 390, 20, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("SOURCE", 32, 144, 120, 14, juce::Justification::centredLeft);
        g.drawText("DESTINATION*", 158, 144, 120, 14, juce::Justification::centredLeft);
        g.drawText("AMOUNT (-128..+127)", 284, 144, 144, 14, juce::Justification::centredLeft);
        g.drawText("SOURCE", 472, 144, 120, 14, juce::Justification::centredLeft);
        g.drawText("DESTINATION", 598, 144, 120, 14, juce::Justification::centredLeft);
        g.drawText("AMOUNT (-128..+127)", 724, 144, 144, 14, juce::Justification::centredLeft);
    } else if (activeTab == 2) {
        drawPanel(20.0f, 110.0f, 860.0f, 446.0f);

        g.setColour(juce::Colour(0xff76f51b));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText(activeFG == 0 ? "FUNCTION GENERATOR 1  (8 SEGMENTS, 63 SHAPES)"
                                 : "FUNCTION GENERATOR 2  (8 SEGMENTS, 63 SHAPES)",
                   190, 122, 420, 22, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("SEG",               28, 156,  34, 14, juce::Justification::centred);
        g.drawText("TYPE",              64, 156,  86, 14, juce::Justification::centredLeft);
        g.drawText("LEVEL (-127..127)", 156, 156, 128, 14, juce::Justification::centredLeft);
        g.drawText("TIME (0..4095ms)",  290, 156, 138, 14, juce::Justification::centredLeft);
        g.drawText("SHAPE (0..62)",     434, 156, 120, 14, juce::Justification::centredLeft);
        g.drawText("COND JUMP (0..15)", 560, 156, 112, 14, juce::Justification::centredLeft);
        g.drawText("CVAL (+> / -<)",    678, 156, 110, 14, juce::Justification::centredLeft);
        g.drawText("DEST",              794, 156,  78, 14, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xffe6e9ed));
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        for (int s = 0; s < 8; ++s)
            g.drawText(juce::String(s), 28, 178 + s * 44, 34, 28, juce::Justification::centred);
    }
 else if (activeTab == 4) {
        drawPanel(20.0f, 110.0f, 422.0f, 274.0f);
        drawPanel(458.0f, 110.0f, 422.0f, 274.0f);
        drawPanel(20.0f, 400.0f, 860.0f, 156.0f);

        // FX A header
        g.setColour(juce::Colour(0xff76f51b));
        g.fillRect(36, 126, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("FX A   //   SPACE & MODULATION", 48, 122, 360, 22, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("EFFECT TYPE", 48, 150, 140, 14, juce::Justification::centredLeft);
        const char* aLbls[] = { "MIX", "TIME / RATE", "FB / DEPTH" };
        for (int i = 0; i < 3; ++i)
            g.drawText(aLbls[i], 58 + i * 126, 220, 92, 14, juce::Justification::centred);

        // FX B header
        g.setColour(juce::Colour(0xff5cc9f5));
        g.fillRect(474, 126, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("FX B   //   DRIVE, MOD & RING", 486, 122, 360, 22, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("EFFECT TYPE", 486, 150, 140, 14, juce::Justification::centredLeft);
        const char* bLbls[] = { "MIX", "RATE / DRV", "FB / DEPTH" };
        for (int i = 0; i < 3; ++i)
            g.drawText(bLbls[i], 496 + i * 126, 220, 92, 14, juce::Justification::centred);

        // Bottom B -> A routing panel
        g.setColour(juce::Colour(0xffd82d23));
        g.fillRect(36, 418, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("B -> A  SERIES / PARALLEL ROUTING", 48, 414, 380, 22, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xffcfd4da));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("FX B -> FX A SEND:", 48, 468, 152, 24, juce::Justification::centredLeft);

        const int bToAVal = static_cast<int>(processor.getAPVTS().getRawParameterValue("fxBtoA")->load());
        const juce::String modeStr = (bToAVal >= 101)
            ? "MODE: 101 (B ONLY -> A)"
            : ("MODE: " + juce::String(bToAVal) + "% B INTO A");
        g.setColour(bToAVal >= 101 ? juce::Colour(0xff76f51b) : juce::Colour(0xff5cc9f5));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText(modeStr, 590, 468, 260, 24, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff8c939c));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText("SIGNAL FLOW:   DUAL LAYERS  ->  FX B  ->  [B->A 0..100% / 101=ONLY]  ->  FX A  ->  STEREO OUT",
                   48, 514, 804, 18, juce::Justification::centredLeft);
    } else if (activeTab == 5) {
        drawPanel(20.0f, 110.0f, 860.0f, 446.0f);
        g.setColour(juce::Colour(0xff76f51b));
        g.fillRect(38, 126, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("PRESET LIBRARY  (.up94)   //   " + juce::String(processor.getPresetManager().getPresetFiles().size()) + " SAVED",
                   50, 122, 520, 22, juce::Justification::centredLeft);
    } else if (activeTab == 6) {
        auto drawLFOCard = [&](float x, const char* title, int shape, juce::Colour col) {
            drawPanel(x, 110.0f, 422.0f, 340.0f);
            g.setColour(col);
            g.fillRect(static_cast<int>(x + 16), 126, 4, 16);
            g.setColour(juce::Colour(0xffeef1f4));
            g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
            g.drawText(title, static_cast<int>(x + 28), 122, 320, 22, juce::Justification::centredLeft);

            g.setColour(juce::Colour(0xff9aa1aa));
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText("WAVEFORM (5 SHAPES)", static_cast<int>(x + 28), 156, 180, 14, juce::Justification::centredLeft);

            // Live waveform preview box on right of dropdown
            const juce::Rectangle<float> wb(x + 224.0f, 162.0f, 174.0f, 84.0f);
            g.setColour(juce::Colour(0xff0b0e0a));
            g.fillRoundedRectangle(wb, 4.0f);
            g.setColour(col.withAlpha(0.28f));
            g.drawHorizontalLine(static_cast<int>(wb.getCentreY()), wb.getX() + 6.0f, wb.getRight() - 6.0f);
            g.drawRoundedRectangle(wb, 4.0f, 1.0f);

            juce::Path p;
            const auto inner = wb.reduced(10.0f, 12.0f);
            const int steps = 80;
            const float shLevels[8] = { 0.7f, -0.5f, 0.3f, 0.9f, -0.8f, 0.1f, -0.2f, 0.6f };
            for (int i = 0; i <= steps; ++i) {
                const float t = static_cast<float>(i) / steps;
                const float ph = std::fmod(t * 2.0f, 1.0f);
                float v = 0.0f;
                switch (shape) {
                    case 0: v = shLevels[std::min(7, static_cast<int>(t * 8.0f))]; break;
                    case 1: v = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f)); break;
                    case 2: v = std::sin(6.2831853f * ph); break;
                    case 3: v = 2.0f * ph - 1.0f; break;
                    case 4: v = (ph < 0.5f) ? 1.0f : -1.0f; break;
                    default: v = std::sin(6.2831853f * ph); break;
                }
                const float px = inner.getX() + t * inner.getWidth();
                const float py = inner.getCentreY() - v * (inner.getHeight() * 0.44f);
                if (i == 0) p.startNewSubPath(px, py);
                else p.lineTo(px, py);
            }
            g.setColour(col.withAlpha(0.26f));
            g.strokePath(p, juce::PathStrokeType(4.0f));
            g.setColour(col);
            g.strokePath(p, juce::PathStrokeType(1.8f));

            g.setColour(juce::Colour(0xffd4d9df));
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            const char* lbls[] = { "RATE (Hz)", "DELAY (s)", "VARIATION", "AMOUNT" };
            for (int i = 0; i < 4; ++i)
                g.drawText(lbls[i], static_cast<int>(x + 28 + i * 98), 286, 84, 14, juce::Justification::centred);

            g.setColour(juce::Colour(0xff8c939c));
            g.setFont(juce::FontOptions(9.5f));
            g.drawText("Patch LFOs to Morph, Pitch, Mix, or Amp via MOD-MATRIX tab.",
                       static_cast<int>(x + 28), 414, 366, 18, juce::Justification::centredLeft);
        };

        const int s1 = static_cast<int>(processor.getAPVTS().getRawParameterValue("lfo1Shape")->load());
        const int s2 = static_cast<int>(processor.getAPVTS().getRawParameterValue("lfo2Shape")->load());
        drawLFOCard(20.0f,  "LFO 1   //   5-WAVEFORM ENGINE", s1, juce::Colour(0xff76f51b));
        drawLFOCard(458.0f, "LFO 2   //   5-WAVEFORM ENGINE", s2, juce::Colour(0xff5cc9f5));
        drawPanel(20.0f, 466.0f, 860.0f, 90.0f);
        g.setColour(juce::Colour(0xffcfd4da));
        g.setFont(juce::FontOptions(11.0f));
        g.drawText("HARDWARE SPEC:   Rate 0.052 - 25 Hz   |   Delay 0 - 13 s (smooth fade-in)   |   Variation 0 - 127 (per-note organic drift)   |   Amount -128..+127",
                   38, 498, 824, 24, juce::Justification::centred);
    } else if (activeTab == 7) {
        auto drawSmpCard = [&](int yTop, const char* title, const juce::String& fileName, const up94::SampleLoopInfo& lp, juce::Colour col) {
            drawPanel(20.0f, static_cast<float>(yTop), 860.0f, 178.0f);
            g.setColour(col);
            g.fillRect(38, yTop + 16, 4, 16);
            g.setColour(juce::Colour(0xffeef1f4));
            g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
            g.drawText(title, 50, yTop + 12, 240, 22, juce::Justification::centredLeft);

            g.setColour(juce::Colour(0xff9aa1aa));
            g.setFont(juce::FontOptions(11.0f));
            g.drawText("WAV: " + fileName, 310, yTop + 12, 540, 22, juce::Justification::centredRight);

            g.setColour(juce::Colour(0xffd4d9df));
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText("START*",      36,  yTop + 48, 80, 14, juce::Justification::centred);
            g.drawText("TRANS (st)",  122, yTop + 48, 80, 14, juce::Justification::centred);
            g.drawText("COARSE (st)", 208, yTop + 48, 80, 14, juce::Justification::centred);
            g.drawText("FINE (1/64)", 294, yTop + 48, 80, 14, juce::Justification::centred);
            g.drawText("DBL+DETUNE",  380, yTop + 48, 80, 14, juce::Justification::centred);
            g.drawText("PAN (L/C/R)", 466, yTop + 48, 80, 14, juce::Justification::centred);

            g.setColour(juce::Colour(0xff8c939c));
            g.setFont(juce::FontOptions(9.5f));
            g.drawText("PLAYBACK & KEYBOARD MODE", 564, yTop + 52, 260, 14, juce::Justification::centredLeft);
            g.drawText("Coarse: -36..+36 st  |  Fine: +/-1 st (1/64 st)  |  Non-Trans: fixed pitch.",
                       564, yTop + 110, 304, 16, juce::Justification::centredLeft);
            if (lp.hasLoop) {
                const char* mode = (lp.loopType == 1) ? "PING-PONG" : ((lp.loopType == 2) ? "REV" : "FWD");
                g.setColour(juce::Colour(0xff76f51b));
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                g.drawText("EMBEDDED LOOP: " + juce::String(static_cast<juce::int64>(lp.loopStart))
                           + " -> " + juce::String(static_cast<juce::int64>(lp.loopEnd)) + "  [" + mode + "]",
                           564, yTop + 134, 304, 16, juce::Justification::centredLeft);
            } else {
                g.setColour(juce::Colour(0xff7e8792));
                g.setFont(juce::FontOptions(9.0f));
                g.drawText("EMBEDDED LOOP: None (loops full WAV if on)",
                           564, yTop + 134, 304, 16, juce::Justification::centredLeft);
            }
        };

        drawSmpCard(110, "PRIMARY SAMPLE CONTROLS",   processor.getPrimarySampleName(),   processor.getPrimarySampleLoop(),   juce::Colour(0xff76f51b));
        drawSmpCard(304, "SECONDARY SAMPLE CONTROLS", processor.getSecondarySampleName(), processor.getSecondarySampleLoop(), juce::Colour(0xff5cc9f5));

        auto drawZoneMap = [&](int yTop, const std::vector<up94::ZoneRangeView>& zones, juce::Colour col) {
            const float zx = 564.0f, zy = static_cast<float>(yTop + 152), zw = 294.0f, zh = 18.0f;
            g.setColour(juce::Colour(0xff0b120d));
            g.fillRoundedRectangle(zx, zy, zw, zh, 3.0f);
            g.setColour(juce::Colour(0x28ffffff));
            g.drawRoundedRectangle(zx, zy, zw, zh, 3.0f, 0.8f);
            if (zones.empty()) {
                g.setColour(juce::Colour(0xff6b727c));
                g.setFont(juce::FontOptions(8.5f));
                g.drawText("KEY MAP: EMPTY", static_cast<int>(zx), static_cast<int>(zy), static_cast<int>(zw), static_cast<int>(zh), juce::Justification::centred);
                return;
            }
            for (const auto& z : zones) {
                const float x0 = zx + 2.0f + (z.loKey / 127.0f) * (zw - 4.0f);
                const float x1 = zx + 2.0f + ((z.hiKey + 1) / 128.0f) * (zw - 4.0f);
                const float y0 = zy + 2.0f + (1.0f - z.hiVel / 127.0f) * (zh - 4.0f);
                const float y1 = zy + 2.0f + (1.0f - z.loVel / 127.0f) * (zh - 4.0f);
                g.setColour(col.withAlpha(0.50f));
                g.fillRect(x0, y0, std::max(1.5f, x1 - x0 - 0.5f), std::max(2.0f, y1 - y0));
                g.setColour(col.withAlpha(0.95f));
                g.drawRect(x0, y0, std::max(1.5f, x1 - x0 - 0.5f), std::max(2.0f, y1 - y0), 0.7f);
            }
        };
        drawZoneMap(110, processor.getPrimaryZoneRanges(),   juce::Colour(0xff76f51b));
        drawZoneMap(304, processor.getSecondaryZoneRanges(), juce::Colour(0xff5cc9f5));

        drawPanel(20.0f, 496.0f, 860.0f, 60.0f);
        const bool anyExb = processor.isPrimaryExb() || processor.isSecondaryExb();
        const juce::String pErr = processor.getPrimaryLoadError();
        const juce::String sErr = processor.getSecondaryLoadError();
        if (anyExb) {
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            if (processor.isPrimaryExb()) {
                g.setColour(juce::Colour(0xff76f51b));
                g.drawText("PRI EXB:", 36, 514, 78, 24, juce::Justification::centredLeft);
            } else if (pErr.isNotEmpty()) {
                g.setColour(juce::Colour(0xfff5a623));
                g.drawText(pErr, 36, 514, 404, 24, juce::Justification::centredLeft);
            }
            if (processor.isSecondaryExb()) {
                g.setColour(juce::Colour(0xff5cc9f5));
                g.drawText("SEC EXB:", 462, 514, 78, 24, juce::Justification::centredLeft);
            } else if (sErr.isNotEmpty()) {
                g.setColour(juce::Colour(0xfff5a623));
                g.drawText(sErr, 462, 514, 404, 24, juce::Justification::centredLeft);
            }
        } else if (pErr.isNotEmpty() || sErr.isNotEmpty()) {
            g.setColour(juce::Colour(0xfff5a623));
            g.setFont(juce::FontOptions(10.5f));
            g.drawText(pErr.isNotEmpty() ? pErr : sErr, 36, 514, 828, 24, juce::Justification::centred);
        } else {
            g.setColour(juce::Colour(0xffcfd4da));
            g.setFont(juce::FontOptions(10.5f));
            g.drawText("TIP:  Load any .WAV, .SFZ, or Emulator X .EXB bank (with SamplePool/*.ebl folder) directly on either layer!",
                       36, 514, 828, 24, juce::Justification::centred);
        }
    } else if (activeTab == 8) {
        // VOICE tab: Portamento (Rate, Shape with live curve plot, Mode) + future Voice expansion card
        drawPanel(20.0f, 110.0f, 860.0f, 232.0f);
        g.setColour(juce::Colour(0xff76f51b));
        g.fillRect(38, 126, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("PORTAMENTO (GLIDE)   //   RATE, SHAPE & MODE", 50, 122, 460, 22, juce::Justification::centredLeft);

        auto drawPortCurve = [&](int x, int y, int w, int h, int shape, juce::Colour col) {
            g.setColour(juce::Colour(0xff0b120d));
            g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), 4.0f);
            g.setColour(juce::Colour(0x33ffffff));
            g.drawRoundedRectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), 4.0f, 1.0f);
            g.setColour(juce::Colour(0x2276f51b));
            g.drawLine(static_cast<float>(x + 8), static_cast<float>(y + h - 8), static_cast<float>(x + w - 8), static_cast<float>(y + 8), 1.0f);

            juce::Path path;
            const int innerW = w - 16;
            const int innerH = h - 16;
            for (int i = 0; i <= 40; ++i) {
                const float u = static_cast<float>(i) / 40.0f;
                const float cy = up94::portamentoShapeCurve(u, shape);
                const float px = static_cast<float>(x + 8) + u * static_cast<float>(innerW);
                const float py = static_cast<float>(y + h - 8) - cy * static_cast<float>(innerH);
                if (i == 0) path.startNewSubPath(px, py);
                else        path.lineTo(px, py);
            }
            g.setColour(col.withAlpha(0.28f));
            g.strokePath(path, juce::PathStrokeType(4.0f));
            g.setColour(col);
            g.strokePath(path, juce::PathStrokeType(1.8f));
            g.setColour(juce::Colour(0xffcfd4da));
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            const juce::String lbl = (shape <= 0) ? "Lin" : ("Ex" + juce::String(shape));
            g.drawText(lbl, x + 6, y + 3, 36, 12, juce::Justification::centredLeft);
        };

        // Section dividers
        g.setColour(juce::Colour(0x22ffffff));
        g.fillRect(310, 154, 1, 168);
        g.fillRect(604, 154, 1, 168);

        // Primary Portamento
        g.setColour(juce::Colour(0xff76f51b));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("PRIMARY LAYER", 46, 156, 200, 16, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("RATE (Off..127)", 46, 174, 92, 14, juce::Justification::centred);
        g.drawText("SHAPE",           152, 174, 108, 14, juce::Justification::centred);
        const int priShp = juce::jmax(0, priPortShapeBox.getSelectedItemIndex());
        drawPortCurve(152, 238, 108, 72, priShp, juce::Colour(0xff76f51b));
        g.setColour(juce::Colour(0xff8c939c));
        g.setFont(juce::FontOptions(9.0f));
        g.drawText("Higher = slower glide", 38, 286, 108, 14, juce::Justification::centred);

        // Secondary Portamento
        g.setColour(juce::Colour(0xff5cc9f5));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("SECONDARY LAYER", 340, 156, 200, 16, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("RATE (Off..127)", 340, 174, 92, 14, juce::Justification::centred);
        g.drawText("SHAPE",           446, 174, 108, 14, juce::Justification::centred);
        const int secShp = juce::jmax(0, secPortShapeBox.getSelectedItemIndex());
        drawPortCurve(446, 238, 108, 72, secShp, juce::Colour(0xff5cc9f5));
        g.setColour(juce::Colour(0xff8c939c));
        g.setFont(juce::FontOptions(9.0f));
        g.drawText("Higher = slower glide", 332, 286, 108, 14, juce::Justification::centred);

        // Portamento Mode
        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("PORTAMENTO MODE", 640, 156, 210, 16, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(10.0f));
        g.drawFittedText("Sets how many simultaneous notes glide from the previous note or chord (Mono to Poly 5 keys). Works in and out of Solo Mode.",
                         640, 240, 210, 68, juce::Justification::topLeft, 5);

        // Crossfade / Cross-Switch Panel (Preset Menu pp. 111-113)
        drawPanel(20.0f, 358.0f, 860.0f, 198.0f);
        g.setColour(juce::Colour(0xff5cc9f5));
        g.fillRect(38, 376, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("CROSSFADE / CROSS-SWITCH   //   ASSIGN 'Crossfade' IN MATRIX", 50, 372, 560, 22, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("XFADE MODE",   46,  408, 126, 14, juce::Justification::centredLeft);
        g.drawText("DIRECTION",    46,  464, 126, 14, juce::Justification::centredLeft);
        g.drawText("BALANCE",      200, 408, 90,  14, juce::Justification::centred);
        g.drawText("AMOUNT",       306, 408, 90,  14, juce::Justification::centred);
        g.drawText("XSWITCH PT",   412, 408, 90,  14, juce::Justification::centred);

        // Live Crossfade Slope Diagram (matching manual p. 112)
        const int gx = 532, gy = 408, gw = 326, gh = 92;
        g.setColour(juce::Colour(0xff0b120d));
        g.fillRoundedRectangle(static_cast<float>(gx), static_cast<float>(gy), static_cast<float>(gw), static_cast<float>(gh), 4.0f);
        g.setColour(juce::Colour(0x33ffffff));
        g.drawRoundedRectangle(static_cast<float>(gx), static_cast<float>(gy), static_cast<float>(gw), static_cast<float>(gh), 4.0f, 1.0f);

        const int xfMode = juce::jmax(0, xfadeModeBox.getSelectedItemIndex());
        const int xfDir  = juce::jmax(0, xfadeDirBox.getSelectedItemIndex());
        const float balN = static_cast<float>(xfadeBal.getValue() / 127.0);
        const float amtN = static_cast<float>(std::max(0.01, xfadeAmt.getValue() / 255.0));
        const float swN  = static_cast<float>(xswPoint.getValue() / 127.0);

        const float pad = 10.0f;
        const float px0 = gx + pad, py0 = gy + pad, pw = gw - 2.0f * pad, ph = gh - 2.0f * pad;
        if (xfMode == 0) {
            g.setColour(juce::Colour(0xff6b727c));
            g.setFont(juce::FontOptions(10.5f));
            g.drawText("Crossfade Off - using main MIX knob", gx, gy, gw, gh, juce::Justification::centred);
        } else if (xfMode == 2) {
            // X-Switch step diagram
            const float sx = px0 + swN * pw;
            const float pVal = (xfDir == 0) ? 1.0f : 0.0f;
            juce::Path pPath, sPath;
            pPath.startNewSubPath(px0, py0 + (1.0f - pVal) * ph);
            pPath.lineTo(sx, py0 + (1.0f - pVal) * ph);
            pPath.lineTo(sx, py0 + pVal * ph);
            pPath.lineTo(px0 + pw, py0 + pVal * ph);

            sPath.startNewSubPath(px0, py0 + pVal * ph);
            sPath.lineTo(sx, py0 + pVal * ph);
            sPath.lineTo(sx, py0 + (1.0f - pVal) * ph);
            sPath.lineTo(px0 + pw, py0 + (1.0f - pVal) * ph);

            g.setColour(juce::Colour(0xff76f51b));
            g.strokePath(pPath, juce::PathStrokeType(2.0f));
            g.setColour(juce::Colour(0xff5cc9f5));
            g.strokePath(sPath, juce::PathStrokeType(2.0f));
            g.setColour(juce::Colour(0xaaffffff));
            g.drawVerticalLine(static_cast<int>(sx), py0, py0 + ph);
            g.setColour(juce::Colour(0xffd4d9df));
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.drawText("X-SWITCH (Note-On only)", gx + 8, gy + 2, gw - 16, 12, juce::Justification::centredLeft);
        } else {
            // X-Fade slope diagram
            juce::Path pPath, sPath;
            for (int i = 0; i <= 48; ++i) {
                const float u = static_cast<float>(i) / 48.0f;
                const float mod = (u - 0.5f) * 2.0f;
                float mix = std::clamp(balN + mod * (0.5f / amtN), 0.0f, 1.0f);
                if (xfDir == 1) mix = 1.0f - mix;
                const float pri = 1.0f - mix;
                const float x = px0 + u * pw;
                if (i == 0) {
                    pPath.startNewSubPath(x, py0 + (1.0f - pri) * ph);
                    sPath.startNewSubPath(x, py0 + (1.0f - mix) * ph);
                } else {
                    pPath.lineTo(x, py0 + (1.0f - pri) * ph);
                    sPath.lineTo(x, py0 + (1.0f - mix) * ph);
                }
            }
            g.setColour(juce::Colour(0xff76f51b));
            g.strokePath(pPath, juce::PathStrokeType(2.0f));
            g.setColour(juce::Colour(0xff5cc9f5));
            g.strokePath(sPath, juce::PathStrokeType(2.0f));
            g.setColour(juce::Colour(0x66ffffff));
            const float bx = px0 + balN * pw;
            g.drawVerticalLine(static_cast<int>(bx), py0, py0 + ph);
            g.setColour(juce::Colour(0xff76f51b));
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.drawText("PRI", gx + 8, gy + 2, 32, 12, juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xff5cc9f5));
            g.drawText("SEC", gx + gw - 40, gy + 2, 32, 12, juce::Justification::centredRight);
        }

        g.setColour(juce::Colour(0xff8c939c));
        g.setFont(juce::FontOptions(9.5f));
        g.drawText("TIP:  Assign Key, Velocity, or ModWhl -> Crossfade in MATRIX.  X-Switch latches at Note-On using XSWITCH PT (064 = E3).  Portamento Poly 3 + Ex4/Ex8 glides chords smoothly!",
                   36, 524, 828, 18, juce::Justification::centred);
    } else if (activeTab == 9) {
        // CTRL tab: Expression & Pre-Modulation Scalers + Footswitch Control & Velocity Curve
        drawPanel(20.0f, 110.0f, 860.0f, 224.0f);
        g.setColour(juce::Colour(0xff76f51b));
        g.fillRect(38, 126, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("EXPRESSION & PRE-MODULATION SCALERS   //   PRESET MENU", 50, 122, 560, 22, juce::Justification::centredLeft);

        // Dividers
        g.setColour(juce::Colour(0x28ffffff));
        g.drawVerticalLine(334, 156.0f, 314.0f);

        g.setColour(juce::Colour(0xff76f51b));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("PITCH BEND RANGE", 38, 160, 128, 14, juce::Justification::centred);
        g.drawText("PRESSURE AMT",    178, 160, 128, 14, juce::Justification::centred);
        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(9.0f));
        g.drawText("Global (+/-2) or 0..12 st", 34, 288, 136, 14, juce::Justification::centred);
        g.drawText("Mono & Poly (-128..+127)",  172, 288, 140, 14, juce::Justification::centred);

        g.setColour(juce::Colour(0xff5cc9f5));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("MIDI CONTROLLER AMOUNT (PRE-MOD-MATRIX, -128..+127)", 376, 156, 450, 14, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("MIDI A (CC1)", 376, 173, 90, 12, juce::Justification::centred);
        g.drawText("MIDI B (CC2)", 496, 173, 90, 12, juce::Justification::centred);
        g.drawText("MIDI C (CC3)", 616, 173, 90, 12, juce::Justification::centred);
        g.drawText("MIDI D (CC4)", 736, 173, 90, 12, juce::Justification::centred);

        // Bottom Card: Footswitch Control & Velocity Curve
        drawPanel(20.0f, 350.0f, 860.0f, 206.0f);
        g.setColour(juce::Colour(0xff5cc9f5));
        g.fillRect(38, 368, 4, 16);
        g.setColour(juce::Colour(0xffeef1f4));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("FOOTSWITCH CONTROL & VELOCITY CURVE", 50, 364, 520, 22, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0x28ffffff));
        g.drawVerticalLine(398, 398.0f, 528.0f);

        g.setColour(juce::Colour(0xffd4d9df));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("FS 1 (CC64)", 46, 414, 86, 14, juce::Justification::centredLeft);
        g.drawText("FS 2 (CC65)", 46, 452, 86, 14, juce::Justification::centredLeft);
        g.drawText("FS 3 (CC66)", 46, 490, 86, 14, juce::Justification::centredLeft);

        g.drawText("CURVE", 438, 392, 128, 12, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9aa1aa));
        g.setFont(juce::FontOptions(9.5f));
        g.drawFittedText("Shapes incoming MIDI Note-On velocity before envelopes and mod matrix.", 438, 446, 128, 56, juce::Justification::topLeft, 4);

        // Live Velocity Curve phosphor plot (matching manual graphs)
        const int vx = 594, vy = 398, vw = 252, vh = 122;
        g.setColour(juce::Colour(0xff0b120d));
        g.fillRoundedRectangle(static_cast<float>(vx), static_cast<float>(vy), static_cast<float>(vw), static_cast<float>(vh), 4.0f);
        g.setColour(juce::Colour(0x33ffffff));
        g.drawRoundedRectangle(static_cast<float>(vx), static_cast<float>(vy), static_cast<float>(vw), static_cast<float>(vh), 4.0f, 1.0f);

        const float pad = 12.0f;
        const float px0 = vx + pad, py0 = vy + pad, pw = vw - 2.0f * pad, ph = vh - 2.0f * pad;
        g.setColour(juce::Colour(0x1effffff));
        for (int i = 1; i < 4; ++i) {
            const float gxLine = px0 + pw * (i / 4.0f);
            const float gyLine = py0 + ph * (i / 4.0f);
            g.drawVerticalLine(static_cast<int>(gxLine), py0, py0 + ph);
            g.drawHorizontalLine(static_cast<int>(gyLine), px0, px0 + pw);
        }
        // Subtle linear reference diagonal
        g.setColour(juce::Colour(0x3376f51b));
        g.drawLine(px0, py0 + ph, px0 + pw, py0, 1.0f);

        const int vcIdx = juce::jmax(0, velCurveBox.getSelectedItemIndex());
        juce::Path vcPath;
        for (int i = 0; i <= 64; ++i) {
            const float u = i / 64.0f;
            const float y = up94::applyVelocityCurve(u, vcIdx);
            const float x = px0 + u * pw;
            const float py = py0 + (1.0f - y) * ph;
            if (i == 0) vcPath.startNewSubPath(x, py);
            else vcPath.lineTo(x, py);
        }
        g.setColour(juce::Colour(0xff76f51b));
        g.strokePath(vcPath, juce::PathStrokeType(2.2f));
        g.setColour(juce::Colour(0xff84fa22));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(velCurveBox.getText(), vx + 10, vy + 4, 80, 14, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff8c939c));
        g.setFont(juce::FontOptions(9.5f));
        g.drawText("TIP:  Negative Pressure/MIDI amounts invert controllers before reaching the Matrix.  Assign FS1-3 to Sustain, Alt Env/Rel, Cross-Switch, or Portamento gate!",
                   36, 528, 828, 18, juce::Justification::centred);
    }

    if (collabBadge.isValid()) {
        const juce::Rectangle<float> badgeRect(20.0f, 559.0f, 132.0f, 31.0f);
        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle(badgeRect, 4.0f);
        g.reduceClipRegion(clip);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(collabBadge, badgeRect, juce::RectanglePlacement::stretchToFit);
        g.restoreState();
        g.setColour(juce::Colour(0x385cc9f5));
        g.drawRoundedRectangle(badgeRect, 4.0f, 0.8f);
    }

    g.setColour(juce::Colour(0xff8c939c));
    g.setFont(juce::FontOptions(10.5f));
    g.drawText("* Latched at Note-On  |  MORPH is Realtime  |  CC1-4 = MIDI A-D  |  CC64-66 = Footsw 1-3",
               170, 566, 684, 16, juce::Justification::centredRight);
}

void UltraProteusAudioProcessorEditor::layoutLayer(LayerWidgets& lw, int yTop) {
    lw.loadBtn.setBounds(182, yTop + 6, 140, 24);
    lw.clearBtn.setBounds(326, yTop + 6, 26, 24);
    lw.fileLabel.setBounds(358, yTop + 6, 250, 24);
    lw.cubeBox.setBounds(598, yTop + 6, 198, 24);
    lw.revBtn.setBounds(804, yTop + 6, 62, 24);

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

void UltraProteusAudioProcessorEditor::layoutFGRows(std::array<FGRow, 8>& rows) {
    for (int s = 0; s < 8; ++s) {
        const int y = 178 + s * 44;
        rows[s].typeBox.setBounds(64, y, 86, 28);
        rows[s].lvlSlider.setBounds(156, y, 128, 28);
        rows[s].msSlider.setBounds(290, y, 138, 28);
        rows[s].shapeBox.setBounds(434, y, 120, 28);
        rows[s].condBox.setBounds(560, y, 112, 28);
        rows[s].cvalSlider.setBounds(678, y, 110, 28);
        rows[s].destBox.setBounds(794, y, 78, 28);
    }
}

void UltraProteusAudioProcessorEditor::resized() {
    const float sx = static_cast<float>(getWidth())  / static_cast<float>(kBaseWidth);
    const float sy = static_cast<float>(getHeight()) / static_cast<float>(kBaseHeight);
    content.setTransform(juce::AffineTransform::scale(sx, sy));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);
}

void UltraProteusAudioProcessorEditor::refreshPresetList() {
    processor.getPresetManager().refresh();
    presetListBox.updateContent();
    presetListBox.repaint();
}

void UltraProteusAudioProcessorEditor::saveCurrentPreset() {
    juce::String status;
    const juce::String name = presetNameEdit.getText().trim();
    const bool copyWavs = presetCopyWavsBtn.getToggleState();
    processor.getPresetManager().savePreset(
        name.isEmpty() ? "Untitled Preset" : name,
        processor.getAPVTS(),
        processor.getPrimarySamplePath(),
        processor.getSecondarySamplePath(),
        copyWavs,
        status);
    presetStatusLabel.setText(status, juce::dontSendNotification);
    presetListBox.updateContent();
    presetListBox.repaint();
    content.repaint();
}

void UltraProteusAudioProcessorEditor::loadSelectedPreset() {
    const int row = presetListBox.getSelectedRow();
    const auto& files = processor.getPresetManager().getPresetFiles();
    if (row < 0 || row >= files.size()) {
        presetStatusLabel.setText("Select a preset from the list first.", juce::dontSendNotification);
        return;
    }

    juce::String priPath, secPath, status;
    if (processor.getPresetManager().loadPreset(files[row], processor.getAPVTS(), priPath, secPath, status)) {
        if (priPath.isNotEmpty() && juce::File(priPath).existsAsFile())
            processor.loadPrimarySample(juce::File(priPath));
        else if (priPath.isEmpty())
            processor.clearPrimarySample();

        if (secPath.isNotEmpty() && juce::File(secPath).existsAsFile())
            processor.loadSecondarySample(juce::File(secPath));
        else if (secPath.isEmpty())
            processor.clearSecondarySample();

        pri.fileLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
        sec.fileLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
        syncExbControls();
        presetNameEdit.setText(processor.getPresetManager().getCurrentPresetName(), juce::dontSendNotification);
        content.repaint();
    }
    presetStatusLabel.setText(status, juce::dontSendNotification);
}

void UltraProteusAudioProcessorEditor::deleteSelectedPreset() {
    const int row = presetListBox.getSelectedRow();
    const auto& files = processor.getPresetManager().getPresetFiles();
    if (row < 0 || row >= files.size()) {
        presetStatusLabel.setText("Select a preset to delete.", juce::dontSendNotification);
        return;
    }
    juce::String status;
    processor.getPresetManager().deletePreset(files[row], status);
    presetStatusLabel.setText(status, juce::dontSendNotification);
    presetListBox.updateContent();
    presetListBox.repaint();
    content.repaint();
}
