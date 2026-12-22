#include "PluginEditor.h"

UltraProteusAudioProcessorEditor::UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(820, 336);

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

    addAndMakeVisible(loadWavBtn);
    loadWavBtn.onClick = [this] {
        auto chooser = std::make_shared<juce::FileChooser>("Select WAV sample", juce::File{}, "*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode, [this, chooser](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile()) processor.loadUserSample(f);
        });
    };
}

void UltraProteusAudioProcessorEditor::paint(juce::Graphics& g) {
    // Rackmount charcoal chassis with classic E-mu green backlit LCD header
    g.fillAll(juce::Colour(0xff1b1d21));
    g.setColour(juce::Colour(0xff0d2f24));
    g.fillRoundedRectangle(20.0f, 18.0f, 780.0f, 54.0f, 6.0f);
    g.setColour(juce::Colour(0xff58e69a));
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    g.drawText("E-MU ULTRAPROTEUS Z-PLANE v0.2.0  //  14-POLE CUBE + DUAL FG", 34, 24, 540, 42, juce::Justification::centredLeft);

    // Knob labels (* = Note-On latched per hardware spec)
    g.setFont(juce::FontOptions(12.0f));
    const char* labels[] = { "FREQ*", "MORPH", "XFORM 2*", "LEVEL*", "DRIVE", "MIX", "LFO 1", "GAIN" };
    for (int i = 0; i < 8; ++i) {
        g.setColour(i == 1 ? juce::Colour(0xff58e69a) : juce::Colours::lightgrey);
        g.drawText(labels[i], 28 + i * 96, 118, 86, 18, juce::Justification::centred);
    }

    g.setColour(juce::Colours::grey);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("* Latched at Note-On  |  MORPH is Realtime", 360, 274, 430, 20, juce::Justification::centredRight);
}

void UltraProteusAudioProcessorEditor::resized() {
    cubeBox.setBounds(606, 32, 178, 26);
    freqSlider.setBounds(28, 138, 86, 92);
    morphSlider.setBounds(124, 138, 86, 92);
    t2Slider.setBounds(220, 138, 86, 92);
    levelSlider.setBounds(316, 138, 86, 92);
    driveSlider.setBounds(412, 138, 86, 92);
    mixSlider.setBounds(508, 138, 86, 92);
    lfoSlider.setBounds(604, 138, 86, 92);
    gainSlider.setBounds(700, 138, 86, 92);

    loadWavBtn.setBounds(28, 268, 152, 30);
    reverseBtn.setBounds(196, 268, 150, 30);
}
