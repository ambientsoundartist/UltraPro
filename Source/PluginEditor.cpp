#include "PluginEditor.h"

UltraProteusAudioProcessorEditor::UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(820, 368);

    const auto& cubes = processor.getCubeLibrary().getCubes();
    for (int i = 0; i < static_cast<int>(cubes.size()); ++i) {
        cubeBox.addItem(cubes[i].name, i + 1);
    }
    addAndMakeVisible(cubeBox);
    cubeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), "cubeIndex", cubeBox);

    auto setupKnob = [this](juce::Slider& s, const juce::String& name) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
        s.setName(name);
        addAndMakeVisible(s);
    };

    setupKnob(freqSlider, "Freq*");
    setupKnob(morphSlider, "Morph");
    setupKnob(t2Slider, "Transform 2*");
    setupKnob(levelSlider, "Level*");
    setupKnob(driveSlider, "Drive");
    setupKnob(mixSlider, "Layer Mix");
    setupKnob(lfoSlider, "LFO 1");
    setupKnob(gainSlider, "Gain");

    auto& apvts = processor.getAPVTS();
    freqAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "freq", freqSlider);
    morphAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "morph", morphSlider);
    t2Att      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "transform2", t2Slider);
    levelAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "filterLevel", levelSlider);
    driveAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "drive", driveSlider);
    mixAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "layerMix", mixSlider);
    lfoAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "lfo1Rate", lfoSlider);
    gainAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gain", gainSlider);

    reverseBtn.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff58e69a));
    addAndMakeVisible(reverseBtn);
    reverseAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "filterReverse", reverseBtn);

    // Primary WAV slot
    addAndMakeVisible(loadPriBtn);
    addAndMakeVisible(clearPriBtn);
    priLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
    priLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    priLabel.setFont(juce::FontOptions(12.0f));
    addAndMakeVisible(priLabel);

    loadPriBtn.onClick = [this] {
        auto chooser = std::make_shared<juce::FileChooser>("Select Primary WAV sample", juce::File{}, "*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode, [this, chooser](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile()) {
                processor.loadPrimarySample(f);
                priLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
            }
        });
    };
    clearPriBtn.onClick = [this] {
        processor.clearPrimarySample();
        priLabel.setText(processor.getPrimarySampleName(), juce::dontSendNotification);
    };

    // Secondary WAV slot
    addAndMakeVisible(loadSecBtn);
    addAndMakeVisible(clearSecBtn);
    secLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
    secLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    secLabel.setFont(juce::FontOptions(12.0f));
    addAndMakeVisible(secLabel);

    loadSecBtn.onClick = [this] {
        auto chooser = std::make_shared<juce::FileChooser>("Select Secondary WAV sample", juce::File{}, "*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode, [this, chooser](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile()) {
                processor.loadSecondarySample(f);
                secLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
            }
        });
    };
    clearSecBtn.onClick = [this] {
        processor.clearSecondarySample();
        secLabel.setText(processor.getSecondarySampleName(), juce::dontSendNotification);
    };
}

void UltraProteusAudioProcessorEditor::paint(juce::Graphics& g) {
    // Rackmount charcoal chassis with classic E-mu green backlit LCD header
    g.fillAll(juce::Colour(0xff1b1d21));
    g.setColour(juce::Colour(0xff0d2f24));
    g.fillRoundedRectangle(20.0f, 18.0f, 780.0f, 54.0f, 6.0f);
    g.setColour(juce::Colour(0xff58e69a));
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    g.drawText("E-MU ULTRAPROTEUS Z-PLANE v0.2.1  //  DUAL WAV + 14-POLE CUBE", 34, 24, 540, 42, juce::Justification::centredLeft);

    // Knob labels (* = Note-On latched per hardware spec)
    g.setFont(juce::FontOptions(12.0f));
    const char* labels[] = { "FREQ*", "MORPH", "XFORM 2*", "LEVEL*", "DRIVE", "MIX", "LFO 1", "GAIN" };
    for (int i = 0; i < 8; ++i) {
        g.setColour(i == 1 ? juce::Colour(0xff58e69a) : juce::Colours::lightgrey);
        g.drawText(labels[i], 28 + i * 96, 108, 86, 18, juce::Justification::centred);
    }

    // Dual WAV slot backdrop
    g.setColour(juce::Colour(0xff252930));
    g.fillRoundedRectangle(20.0f, 244.0f, 780.0f, 82.0f, 6.0f);

    g.setColour(juce::Colours::grey);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("* Latched at Note-On  |  MORPH is Realtime  |  MIX: 0.00 = Primary, 1.00 = Secondary",
               28, 336, 764, 20, juce::Justification::centredRight);
}

void UltraProteusAudioProcessorEditor::resized() {
    cubeBox.setBounds(606, 32, 178, 26);
    freqSlider.setBounds(28, 128, 86, 92);
    morphSlider.setBounds(124, 128, 86, 92);
    t2Slider.setBounds(220, 128, 86, 92);
    levelSlider.setBounds(316, 128, 86, 92);
    driveSlider.setBounds(412, 128, 86, 92);
    mixSlider.setBounds(508, 128, 86, 92);
    lfoSlider.setBounds(604, 128, 86, 92);
    gainSlider.setBounds(700, 128, 86, 92);

    // Primary WAV row
    loadPriBtn.setBounds(34, 256, 156, 26);
    clearPriBtn.setBounds(194, 256, 28, 26);
    priLabel.setBounds(230, 256, 340, 26);

    // Secondary WAV row
    loadSecBtn.setBounds(34, 290, 156, 26);
    clearSecBtn.setBounds(194, 290, 28, 26);
    secLabel.setBounds(230, 290, 340, 26);

    reverseBtn.setBounds(624, 272, 156, 28);
}
