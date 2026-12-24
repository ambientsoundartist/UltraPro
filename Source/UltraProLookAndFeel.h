#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

// Custom LookAndFeel inspired by the 1994 E-mu UltraProteus rackmount front panel
// and the user's classic UltraPro Kontakt faceplate:
// - Matte black anodized brushed aluminum chassis
// - Crimson red accent rule & UltraPro wordmark
// - Recessed lime-green backlit 16x2 dot-matrix LCD
// - Matte black hardware rotary knobs with white pointer notch & metallic skirt
// - Tactile dark push buttons with subtle specular top bevel
class UltraProLookAndFeel : public juce::LookAndFeel_V4 {
public:
    UltraProLookAndFeel() {
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141618));
        setColour(juce::ComboBox::textColourId,       juce::Colour(0xffe6e9ed));
        setColour(juce::ComboBox::outlineColourId,    juce::Colour(0xff3e434a));
        setColour(juce::ComboBox::arrowColourId,      juce::Colour(0xffc92a22));

        setColour(juce::PopupMenu::backgroundColourId,           juce::Colour(0xff181a1d));
        setColour(juce::PopupMenu::textColourId,                 juce::Colour(0xffe6e9ed));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff8a1d17));
        setColour(juce::PopupMenu::highlightedTextColourId,       juce::Colours::white);

        setColour(juce::Slider::textBoxTextColourId,       juce::Colour(0xffe8ecef));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff101214));
        setColour(juce::Slider::textBoxOutlineColourId,    juce::Colour(0xff34383f));
        setColour(juce::Slider::thumbColourId,             juce::Colour(0xffd2d6dc));
        setColour(juce::Slider::trackColourId,             juce::Colour(0xff67e815));
        setColour(juce::Slider::backgroundColourId,        juce::Colour(0xff111315));

        setColour(juce::TextButton::buttonColourId,   juce::Colour(0xff202226));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff2d3138));
        setColour(juce::TextButton::textColourOffId,  juce::Colour(0xffdfe3e8));
        setColour(juce::TextButton::textColourOnId,   juce::Colour(0xff76f51b));
    }

    // Hardware-style dark machined rotary knob with crisp white indicator line
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override {
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float r  = juce::jmax(8.0f, juce::jmin(static_cast<float>(width), static_cast<float>(height)) * 0.5f - 3.0f);
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Soft drop shadow
        g.setColour(juce::Colour(0x88000000));
        g.fillEllipse(cx - r + 1.5f, cy - r + 2.5f, r * 2.0f, r * 2.0f);

        // Outer metallic collar / skirt
        juce::ColourGradient skirt(
            juce::Colour(0xff4a4f57), cx, cy - r,
            juce::Colour(0xff0b0c0e), cx, cy + r, false);
        g.setGradientFill(skirt);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

        // Subtle recessed track groove arc
        juce::Path arcBg;
        arcBg.addCentredArc(cx, cy, r + 1.8f, r + 1.8f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff101113));
        g.strokePath(arcBg, juce::PathStrokeType(2.0f));

        // Subtle backlit green active arc
        if (sliderPos > 0.005f) {
            juce::Path arcVal;
            arcVal.addCentredArc(cx, cy, r + 1.8f, r + 1.8f, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(juce::Colour(0xb068eb16));
            g.strokePath(arcVal, juce::PathStrokeType(2.0f));
        }

        // Inner matte black knob cap (classic UltraProteus VOLUME / DATA style)
        const float capR = r * 0.78f;
        juce::ColourGradient cap(
            juce::Colour(0xff34383f), cx - capR * 0.3f, cy - capR * 0.45f,
            juce::Colour(0xff121417), cx + capR * 0.3f, cy + capR * 0.5f, true);
        g.setGradientFill(cap);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Fine top rim highlight
        g.setColour(juce::Colour(0x38ffffff));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Crisp white pointer notch
        juce::Path pointer;
        const float pW = juce::jmax(1.8f, r * 0.11f);
        pointer.addRoundedRectangle(-pW * 0.5f, -capR + 1.5f, pW, capR * 0.62f, 0.8f);
        g.setColour(juce::Colour(0xfff4f6f8));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    // Tactile dark hardware push button (MASTER / PRESET / MIDIMAP / HYPER vibe)
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f, 0.5f);
        const float corner = juce::jmin(5.0f, bounds.getHeight() * 0.28f);

        // Outer recessed bezel
        g.setColour(juce::Colour(0xff0b0c0e));
        g.fillRoundedRectangle(bounds, corner);

        auto inner = bounds.reduced(1.2f, 1.2f);
        auto topCol = backgroundColour.brighter(shouldDrawButtonAsDown ? -0.15f : (shouldDrawButtonAsHighlighted ? 0.20f : 0.10f));
        auto botCol = backgroundColour.darker(shouldDrawButtonAsDown ? 0.10f : 0.35f);

        juce::ColourGradient grad(topCol, inner.getX(), inner.getY(),
                                  botCol, inner.getX(), inner.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(inner, corner - 1.0f);

        // Subtle metallic rim
        g.setColour(shouldDrawButtonAsHighlighted ? juce::Colour(0x5576f51b) : juce::Colour(0x2effffff));
        g.drawRoundedRectangle(inner, corner - 1.0f, 1.0f);
    }

    // Sleek recessed horizontal slider (for PatchCord / FG bars)
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float,
                          const juce::Slider::SliderStyle, juce::Slider&) override {
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float trackH = 5.0f;
        auto track = juce::Rectangle<float>(static_cast<float>(x), cy - trackH * 0.5f,
                                            static_cast<float>(width), trackH);

        g.setColour(juce::Colour(0xff0d0f11));
        g.fillRoundedRectangle(track, 2.5f);
        g.setColour(juce::Colour(0xff30343a));
        g.drawRoundedRectangle(track, 2.5f, 0.8f);

        // Active fill from center or left
        const float fillW = juce::jmax(0.0f, sliderPos - static_cast<float>(x));
        if (fillW > 1.0f) {
            g.setColour(juce::Colour(0xb05fdc12));
            g.fillRoundedRectangle(static_cast<float>(x), cy - trackH * 0.5f, fillW, trackH, 2.5f);
        }

        // Tactile white/silver fader cap
        const float thumbW = 9.0f;
        const float thumbH = 14.0f;
        juce::Rectangle<float> thumb(sliderPos - thumbW * 0.5f, cy - thumbH * 0.5f, thumbW, thumbH);
        g.setColour(juce::Colour(0xaa000000));
        g.fillRoundedRectangle(thumb.translated(1.0f, 1.5f), 2.0f);
        juce::ColourGradient tGrad(juce::Colour(0xff4a4f57), thumb.getX(), thumb.getY(),
                                   juce::Colour(0xff191b1f), thumb.getX(), thumb.getBottom(), false);
        g.setGradientFill(tGrad);
        g.fillRoundedRectangle(thumb, 2.0f);
        g.setColour(juce::Colours::white);
        g.fillRect(sliderPos - 0.75f, cy - thumbH * 0.35f, 1.5f, thumbH * 0.70f);
    }

    // Toggle button with vintage red/green LED indicator dot
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool) override {
        const auto bounds = button.getLocalBounds().toFloat();
        const float ledSize = 10.0f;
        const float ledX = bounds.getX() + 4.0f;
        const float ledY = bounds.getCentreY() - ledSize * 0.5f;

        // Recessed LED housing
        g.setColour(juce::Colour(0xff0a0b0d));
        g.fillEllipse(ledX - 1.5f, ledY - 1.5f, ledSize + 3.0f, ledSize + 3.0f);

        if (button.getToggleState()) {
            // Glowing crimson-red LED (matches UltraProteus POWER/MIDI LEDs)
            g.setColour(juce::Colour(0x55ff2a1f));
            g.fillEllipse(ledX - 3.0f, ledY - 3.0f, ledSize + 6.0f, ledSize + 6.0f);
            g.setColour(juce::Colour(0xffff3b30));
            g.fillEllipse(ledX, ledY, ledSize, ledSize);
            g.setColour(juce::Colour(0xaaffd5d0));
            g.fillEllipse(ledX + 2.5f, ledY + 2.0f, 3.0f, 3.0f);
        } else {
            g.setColour(juce::Colour(0xff2c1211));
            g.fillEllipse(ledX, ledY, ledSize, ledSize);
        }

        g.setColour(shouldDrawButtonAsHighlighted ? juce::Colours::white : juce::Colour(0xffdfe3e8));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText(button.getButtonText(),
                   static_cast<int>(ledX + ledSize + 7.0f), 0,
                   button.getWidth() - static_cast<int>(ledX + ledSize + 8.0f), button.getHeight(),
                   juce::Justification::centredLeft);
    }

    // Helper: draw authentic recessed brushed-aluminum faceplate with red rule & rack screws
    static void drawRackFaceplate(juce::Graphics& g, int w, int h) {
        // Vertical dark anodized sheen
        juce::ColourGradient base(
            juce::Colour(0xff222428), 0.0f, 0.0f,
            juce::Colour(0xff131417), 0.0f, static_cast<float>(h), false);
        g.setGradientFill(base);
        g.fillAll();

        // Subtle procedural horizontal brushed-metal lines
        for (int y = 0; y < h; y += 2) {
            const float v = static_cast<float>((y * 37) % 19) / 19.0f;
            const uint8_t alpha = static_cast<uint8_t>(v * 11.0f);
            g.setColour(juce::Colour::fromRGBA(255, 255, 255, alpha));
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));
        }

        // Signature crimson-red top accent stripe (matches Kontakt UltraPro & hardware underline)
        g.setColour(juce::Colour(0xffcc261e));
        g.fillRect(0, 0, w, 4);
        g.setColour(juce::Colour(0xff520d0a));
        g.drawHorizontalLine(4, 0.0f, static_cast<float>(w));

        // Subtle rackmount screw heads on edges
        auto drawScrew = [&](float sx, float sy) {
            g.setColour(juce::Colour(0xff0b0c0e));
            g.fillEllipse(sx - 5.5f, sy - 5.5f, 11.0f, 11.0f);
            g.setColour(juce::Colour(0xff3b4048));
            g.fillEllipse(sx - 4.0f, sy - 4.0f, 8.0f, 8.0f);
            g.setColour(juce::Colour(0xff141619));
            g.drawLine(sx - 2.8f, sy - 1.5f, sx + 2.8f, sy + 1.5f, 1.3f);
        };
        drawScrew(10.0f, 18.0f);
        drawScrew(static_cast<float>(w) - 10.0f, 18.0f);
        drawScrew(10.0f, static_cast<float>(h) - 14.0f);
        drawScrew(static_cast<float>(w) - 10.0f, static_cast<float>(h) - 14.0f);
    }

    // Helper: draw authentic 16x2 backlit lime-green LCD bezel & matrix text
    static void drawGreenLCD(juce::Graphics& g, juce::Rectangle<float> bezel,
                             const juce::String& line1, const juce::String& line2) {
        // Outer recessed black plastic frame
        g.setColour(juce::Colour(0xff08090a));
        g.fillRoundedRectangle(bezel, 4.0f);
        g.setColour(juce::Colour(0xff3a3e45));
        g.drawRoundedRectangle(bezel, 4.0f, 1.2f);

        auto screen = bezel.reduced(5.0f, 5.0f);
        // Classic glowing E-mu lime-green LCD backlight
        juce::ColourGradient backlight(
            juce::Colour(0xff84fa22), screen.getCentreX(), screen.getY(),
            juce::Colour(0xff52ce0c), screen.getCentreX(), screen.getBottom(), false);
        g.setGradientFill(backlight);
        g.fillRoundedRectangle(screen, 2.0f);

        // Subtle dark dot-matrix cell shading
        g.setColour(juce::Colour(0x16002200));
        for (float px = screen.getX() + 4.0f; px < screen.getRight() - 2.0f; px += 4.0f)
            g.drawVerticalLine(static_cast<int>(px), screen.getY(), screen.getBottom());
        for (float py = screen.getY() + 3.0f; py < screen.getBottom() - 2.0f; py += 3.0f)
            g.drawHorizontalLine(static_cast<int>(py), screen.getX(), screen.getRight());

        // Inner top glass shadow
        g.setColour(juce::Colour(0x3a000000));
        g.fillRect(screen.getX(), screen.getY(), screen.getWidth(), 3.0f);

        // Crisp dark olive monospace LCD characters
        g.setColour(juce::Colour(0xff0f2604));
        g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::bold));
        g.drawText(line1, screen.reduced(8.0f, 3.0f).withHeight(screen.getHeight() * 0.48f),
                   juce::Justification::centredLeft, true);
        g.drawText(line2, screen.reduced(8.0f, 3.0f).withTrimmedTop(screen.getHeight() * 0.44f),
                   juce::Justification::centredLeft, true);
    }
};
