#include "PluginEditor.h"

UltraProteusAudioProcessorEditor::UltraProteusAudioProcessorEditor(UltraProteusAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(720, 320);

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

    setupKnob(freqSlider, "Freq");
    setupKnob(morphSlider, "Morph");
    setupKnob(t2Slider, "Transform 2");
    setupKnob(driveSlider, "Drive");
    setupKnob(mixSlider, "Layer Mix");
    setupKnob(lfoSlider, "LFO 1");
    setupKnob(gainSlider, "Gain");

    auto& apvts = processor.getAPVTS();
    freqAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "freq", freqSlider);
    morphAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "morph", morphSlider);
    t2Att    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "transform2", t2Slider);
    driveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "drive", driveSlider);
    mixAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "layerMix", mixSlider);
    lfoAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "lfo1Rate", lfoSlider);
    gainAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gain", gainSlider);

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
    g.fillRoundedRectangle(20.0f, 18.0f, 680.0f, 54.0f, 6.0f);
    g.setColour(juce::Colour(0xff58e69a));
    g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    g.drawText("E-MU ULTRAPROTEUS Z-PLANE  //  14-POLE CUBE + DUAL 8-SEG FG", 34, 24, 480, 42, juce::Justification::centredLeft);

    // Knob labels
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(12.0f));
    const char* labels[] = { "FREQ", "MORPH", "XFORM 2", "DRIVE", "MIX", "LFO 1", "GAIN" };
    for (int i = 0; i < 7; ++i) {
        g.drawText(labels[i], 28 + i * 96, 118, 86, 18, juce::Justification::centred);
    }
}

void UltraProteusAudioProcessorEditor::resized() {
    cubeBox.setBounds(520, 32, 164, 26);
    freqSlider.setBounds(28, 138, 86, 92);
    morphSlider.setBounds(124, 138, 86, 92);
    t2Slider.setBounds(220, 138, 86, 92);
    driveSlider.setBounds(316, 138, 86, 92);
    mixSlider.setBounds(412, 138, 86, 92);
    lfoSlider.setBounds(508, 138, 86, 92);
    gainSlider.setBounds(604, 138, 86, 92);
    loadWavBtn.setBounds(28, 258, 160, 30);
}
