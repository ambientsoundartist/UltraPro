#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <array>
#include <cmath>
#include <algorithm>

// Pure procedural recessed CRT/LCD hardware displays for v0.5.3:
// 1. Live Output Oscilloscope (ring buffer waveform)
// 2. Live Envelopes (Primary AHDSR, Secondary AHDSR, Aux DAHDSR) + FG1/FG2 meters
// 3. Live Dual 14-Pole Z-Plane Filter Frequency Response (20 Hz - 18 kHz log scale)
class LiveScopes : public juce::Component {
public:
    explicit LiveScopes(UltraProteusAudioProcessor& p) : processor(p) {
        setOpaque(false);
    }

    void paint(juce::Graphics& g) override {
        const auto& tel = processor.getScopeTelemetry();
        auto& apvts = processor.getAPVTS();
        auto loadF = [&](const char* id) { return apvts.getRawParameterValue(id)->load(); };

        const float w = static_cast<float>(getWidth());
        const float h = static_cast<float>(getHeight());
        const float gap = 16.0f;
        const float topH = 182.0f;
        const float halfW = (w - gap) * 0.5f;

        // 1. Top-Left: Oscilloscope
        drawOscilloscope(g, { 0.0f, 0.0f, halfW, topH }, tel);

        // 2. Top-Right: Live Envelopes & FG Meters
        drawEnvelopesAndMods(g, { halfW + gap, 0.0f, halfW, topH }, tel, loadF);

        // 3. Bottom Full-Width: Dual 14-Pole Z-Plane Filter Response
        drawDualFilterDisplay(g, { 0.0f, topH + gap, w, h - topH - gap }, tel, loadF);
    }

private:
    static void drawScreenFrame(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent) {
        // Outer recessed bezel
        g.setColour(juce::Colour(0xff0b0d0a));
        g.fillRoundedRectangle(r, 6.0f);
        // Subtle phosphor glass radial gradient
        juce::ColourGradient grad(juce::Colour(0xff132210), r.getCentreX(), r.getCentreY(),
                                  juce::Colour(0xff070a06), r.getX(), r.getBottom(), true);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r.reduced(2.0f), 4.5f);

        // Bezel rim highlight
        g.setColour(juce::Colour(0xff2d3339));
        g.drawRoundedRectangle(r, 6.0f, 1.2f);
        g.setColour(juce::Colour(0x28ffffff));
        g.drawRoundedRectangle(r.reduced(1.5f), 5.0f, 0.7f);

        // Title bar inside screen
        g.setColour(accent);
        g.fillRect(r.getX() + 10.0f, r.getY() + 8.0f, 3.0f, 11.0f);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(title, static_cast<int>(r.getX() + 18.0f), static_cast<int>(r.getY() + 6.0f),
                   static_cast<int>(r.getWidth() - 120.0f), 14, juce::Justification::centredLeft);
    }

    static void drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> bounds, const ScopeTelemetry& tel) {
        const juce::Colour green(0xff76f51b);
        drawScreenFrame(g, bounds, "LIVE OSCILLOSCOPE", green);

        const int activeVoices = tel.activeVoices.load(std::memory_order_relaxed);
        g.setColour(activeVoices > 0 ? green : juce::Colour(0xff5e7a4d));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("VOICES: " + juce::String(activeVoices),
                   static_cast<int>(bounds.getRight() - 96.0f), static_cast<int>(bounds.getY() + 6.0f),
                   86, 14, juce::Justification::centredRight);

        const auto plot = bounds.reduced(12.0f, 26.0f).translated(0.0f, 6.0f);

        // Graticule grid
        g.setColour(juce::Colour(0x1f76f51b));
        for (int i = 1; i < 8; ++i) {
            const float gx = plot.getX() + plot.getWidth() * (i / 8.0f);
            g.drawVerticalLine(static_cast<int>(gx), plot.getY(), plot.getBottom());
        }
        for (int j = 1; j < 4; ++j) {
            const float gy = plot.getY() + plot.getHeight() * (j / 4.0f);
            g.drawHorizontalLine(static_cast<int>(gy), plot.getX(), plot.getRight());
        }
        // Center zero line
        g.setColour(juce::Colour(0x4076f51b));
        g.drawHorizontalLine(static_cast<int>(plot.getCentreY()), plot.getX(), plot.getRight());

        // Copy ring buffer oldest -> newest
        constexpr int N = ScopeTelemetry::kRingSize;
        const int wp = tel.writePos.load(std::memory_order_acquire);
        juce::Path wave;
        float peak = 0.0f;
        for (int i = 0; i < N; ++i) {
            const float s = tel.ring[(wp + i) & (N - 1)].load(std::memory_order_relaxed);
            peak = std::max(peak, std::abs(s));
            const float x = plot.getX() + (static_cast<float>(i) / (N - 1)) * plot.getWidth();
            const float y = plot.getCentreY() - std::clamp(s, -1.0f, 1.0f) * (plot.getHeight() * 0.46f);
            if (i == 0) wave.startNewSubPath(x, y);
            else wave.lineTo(x, y);
        }

        // Soft phosphor glow + crisp core trace
        g.setColour(green.withAlpha(0.24f));
        g.strokePath(wave, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(green);
        g.strokePath(wave, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(juce::Colour(0xff84a86e));
        g.setFont(juce::FontOptions(9.0f));
        g.drawText("PK: " + juce::String(peak, 2),
                   static_cast<int>(plot.getX()), static_cast<int>(plot.getBottom() + 2.0f),
                   80, 12, juce::Justification::centredLeft);
    }

    template <typename LoadFn>
    static void drawEnvelopesAndMods(juce::Graphics& g, juce::Rectangle<float> bounds,
                                     const ScopeTelemetry& tel, LoadFn&& loadF) {
        const juce::Colour cyan(0xff5cc9f5);
        const juce::Colour green(0xff76f51b);
        const juce::Colour amber(0xffffb83d);
        drawScreenFrame(g, bounds, "LIVE ENVELOPES  &  FUNC GENS", cyan);

        const auto area = bounds.reduced(12.0f, 26.0f).translated(0.0f, 6.0f);
        const float envRowH = 38.0f;
        const float meterW = 68.0f;
        const float curveW = area.getWidth() - meterW - 10.0f;

        auto drawEnvRow = [&](int rowIdx, const char* label, juce::Colour col,
                              float dly01, float a01, float h01, float d01, float s01, float r01,
                              float liveLevel) {
            const float y0 = area.getY() + rowIdx * envRowH;
            const juce::Rectangle<float> cr(area.getX(), y0, curveW, envRowH - 6.0f);

            // Row baseline
            g.setColour(juce::Colour(0x1effffff));
            g.drawHorizontalLine(static_cast<int>(cr.getBottom()), cr.getX(), cr.getRight());

            // Label
            g.setColour(col);
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.drawText(label, static_cast<int>(cr.getX() + 2.0f), static_cast<int>(cr.getY()),
                       46, 12, juce::Justification::centredLeft);

            // Compute proportional AHDSR/DAHDSR contour segments
            const float padL = 44.0f;
            const float span = cr.getWidth() - padL - 4.0f;
            const float wDly = dly01 * 0.14f * span;
            const float wA   = (0.04f + a01 * 0.22f) * span;
            const float wH   = (h01 * 0.14f) * span;
            const float wD   = (0.04f + d01 * 0.22f) * span;
            const float wR   = (0.04f + r01 * 0.22f) * span;
            const float wS   = std::max(10.0f, span - (wDly + wA + wH + wD + wR));

            const float baseY = cr.getBottom() - 2.0f;
            const float topY  = cr.getY() + 4.0f;
            const float susY  = baseY - std::clamp(s01, 0.0f, 1.0f) * (baseY - topY);

            float x = cr.getX() + padL;
            juce::Path p;
            p.startNewSubPath(x, baseY);
            x += wDly; p.lineTo(x, baseY);
            x += wA;   p.lineTo(x, topY);
            x += wH;   p.lineTo(x, topY);
            x += wD;   p.lineTo(x, susY);
            x += wS;   p.lineTo(x, susY);
            x += wR;   p.lineTo(x, baseY);

            juce::Path fill = p;
            fill.lineTo(cr.getX() + padL, baseY);
            fill.closeSubPath();
            g.setColour(col.withAlpha(0.14f));
            g.fillPath(fill);
            g.setColour(col.withAlpha(0.9f));
            g.strokePath(p, juce::PathStrokeType(1.4f));

            // Live animated level bar & glowing dot on the right of the row
            const juce::Rectangle<float> bar(area.getX() + curveW + 10.0f, y0 + 7.0f, meterW, 14.0f);
            g.setColour(juce::Colour(0xff181c1a));
            g.fillRoundedRectangle(bar, 2.0f);
            const float lv = std::clamp(liveLevel, 0.0f, 1.0f);
            if (lv > 0.005f) {
                g.setColour(col.withAlpha(0.85f));
                g.fillRoundedRectangle(bar.getX() + 1.0f, bar.getY() + 1.0f,
                                       (bar.getWidth() - 2.0f) * lv, bar.getHeight() - 2.0f, 1.5f);
            }
            g.setColour(col.withAlpha(0.35f));
            g.drawRoundedRectangle(bar, 2.0f, 0.8f);
        };

        drawEnvRow(0, "PRI", green, 0.0f,
                   loadF("priA") / 99.0f, loadF("priH") / 99.0f, loadF("priD") / 99.0f,
                   loadF("priS") / 99.0f, loadF("priR") / 99.0f,
                   tel.priEnv.load(std::memory_order_relaxed));

        drawEnvRow(1, "SEC", cyan, 0.0f,
                   loadF("secA") / 99.0f, loadF("secH") / 99.0f, loadF("secD") / 99.0f,
                   loadF("secS") / 99.0f, loadF("secR") / 99.0f,
                   tel.secEnv.load(std::memory_order_relaxed));

        drawEnvRow(2, "AUX", amber, loadF("auxDelay") / 127.0f,
                   loadF("auxA") / 99.0f, loadF("auxH") / 99.0f, loadF("auxD") / 99.0f,
                   loadF("auxS") / 99.0f, loadF("auxR") / 99.0f,
                   std::abs(tel.auxEnv.load(std::memory_order_relaxed)));

        // Bottom strip: Live bipolar FG1 & FG2 meters
        auto drawBipolarFG = [&](float x, float wMeter, const char* name, float val, juce::Colour col) {
            const float y = area.getBottom() - 16.0f;
            g.setColour(col);
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.drawText(name, static_cast<int>(x), static_cast<int>(y), 30, 14, juce::Justification::centredLeft);
            const juce::Rectangle<float> br(x + 30.0f, y + 2.0f, wMeter - 30.0f, 10.0f);
            g.setColour(juce::Colour(0xff181c1a));
            g.fillRoundedRectangle(br, 2.0f);
            const float mid = br.getCentreX();
            const float v = std::clamp(val, -1.0f, 1.0f);
            if (std::abs(v) > 0.01f) {
                const float span = (br.getWidth() * 0.5f - 1.0f) * std::abs(v);
                const float bx = v >= 0.0f ? mid : mid - span;
                g.setColour(col.withAlpha(0.88f));
                g.fillRect(bx, br.getY() + 1.5f, span, br.getHeight() - 3.0f);
            }
            g.setColour(juce::Colour(0x50ffffff));
            g.drawVerticalLine(static_cast<int>(mid), br.getY(), br.getBottom());
            g.setColour(col.withAlpha(0.35f));
            g.drawRoundedRectangle(br, 2.0f, 0.8f);
        };

        const float half = (area.getWidth() - 14.0f) * 0.5f;
        drawBipolarFG(area.getX(), half, "FG 1", tel.fg1.load(std::memory_order_relaxed), green);
        drawBipolarFG(area.getX() + half + 14.0f, half, "FG 2", tel.fg2.load(std::memory_order_relaxed), cyan);
    }

    template <typename LoadFn>
    void drawDualFilterDisplay(juce::Graphics& g, juce::Rectangle<float> bounds,
                               const ScopeTelemetry& tel, LoadFn&& loadF) const {
        const juce::Colour green(0xff76f51b);
        const juce::Colour cyan(0xff5cc9f5);
        drawScreenFrame(g, bounds, "DUAL 14-POLE Z-PLANE FILTER RESPONSE  (20 Hz - 18 kHz)", green);

        const int priIdx = static_cast<int>(loadF("priCube"));
        const int secIdx = static_cast<int>(loadF("secCube"));
        const auto* priCube = processor.getCubeLibrary().getCube(priIdx);
        const auto* secCube = processor.getCubeLibrary().getCube(secIdx);

        const float priMorph = tel.priMorph.load(std::memory_order_relaxed);
        const float secMorph = tel.secMorph.load(std::memory_order_relaxed);
        const float priFreq  = loadF("priFreq");
        const float secFreq  = loadF("secFreq");
        const float priX2    = loadF("priXform2");
        const float secX2    = loadF("secXform2");
        const float priLvl   = loadF("priLevel");
        const float secLvl   = loadF("secLevel");
        const bool  priRev   = loadF("priReverse") > 0.5f;
        const bool  secRev   = loadF("secReverse") > 0.5f;
        const double sr      = tel.sampleRate.load(std::memory_order_relaxed);

        // Legend readouts in top-right of filter screen
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        const juce::String pName = (priCube != nullptr) ? juce::String(priCube->name) : "None";
        const juce::String sName = (secCube != nullptr) ? juce::String(secCube->name) : "None";
        g.setColour(green);
        g.drawText("PRI: " + pName + "  M=" + juce::String(priMorph, 2) + (priRev ? " [REV]" : ""),
                   static_cast<int>(bounds.getRight() - 440.0f), static_cast<int>(bounds.getY() + 6.0f),
                   210, 14, juce::Justification::centredRight);
        g.setColour(cyan);
        g.drawText("SEC: " + sName + "  M=" + juce::String(secMorph, 2) + (secRev ? " [REV]" : ""),
                   static_cast<int>(bounds.getRight() - 222.0f), static_cast<int>(bounds.getY() + 6.0f),
                   210, 14, juce::Justification::centredRight);

        const auto plot = bounds.reduced(34.0f, 26.0f).translated(6.0f, 4.0f);
        constexpr float fMin = 20.0f;
        constexpr float fMax = 18000.0f;
        constexpr float dbMin = -42.0f;
        constexpr float dbMax = 30.0f;

        auto freqToX = [&](float f) {
            return plot.getX() + (std::log(f / fMin) / std::log(fMax / fMin)) * plot.getWidth();
        };
        auto dbToY = [&](float db) {
            const float norm = (std::clamp(db, dbMin, dbMax) - dbMin) / (dbMax - dbMin);
            return plot.getBottom() - norm * plot.getHeight();
        };

        // Frequency grid lines
        const float fTicks[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
        const char* fLbls[]  = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
        g.setFont(juce::FontOptions(8.5f));
        for (int i = 0; i < 8; ++i) {
            const float x = freqToX(fTicks[i]);
            g.setColour(juce::Colour(0x1f76f51b));
            g.drawVerticalLine(static_cast<int>(x), plot.getY(), plot.getBottom());
            g.setColour(juce::Colour(0xff6b8c58));
            g.drawText(fLbls[i], static_cast<int>(x - 16.0f), static_cast<int>(plot.getBottom() + 2.0f),
                       32, 12, juce::Justification::centred);
        }

        // dB grid lines
        const float dbTicks[] = { -36.0f, -24.0f, -12.0f, 0.0f, 12.0f, 24.0f };
        for (float db : dbTicks) {
            const float y = dbToY(db);
            g.setColour(db == 0.0f ? juce::Colour(0x4576f51b) : juce::Colour(0x1c76f51b));
            g.drawHorizontalLine(static_cast<int>(y), plot.getX(), plot.getRight());
            g.setColour(juce::Colour(0xff6b8c58));
            g.drawText((db > 0 ? "+" : "") + juce::String(static_cast<int>(db)),
                       static_cast<int>(plot.getX() - 28.0f), static_cast<int>(y - 6.0f),
                       24, 12, juce::Justification::centredRight);
        }

        // Plot helper for one 14-pole Z-Plane filter
        auto drawCurve = [&](const up94::ZPlaneCube* cube, float fN, float mN, float t2N, float lvlN, bool rev, juce::Colour col) {
            if (cube == nullptr) return;
            constexpr int kPoints = 180;
            juce::Path line;
            for (int i = 0; i < kPoints; ++i) {
                const float t = static_cast<float>(i) / (kPoints - 1);
                const float hz = fMin * std::pow(fMax / fMin, t);
                const float db = up94::ZPlaneFilter::computeMagnitudeDB(cube, fN, mN, t2N, rev, hz, sr, lvlN);
                const float x = plot.getX() + t * plot.getWidth();
                const float y = dbToY(db);
                if (i == 0) line.startNewSubPath(x, y);
                else line.lineTo(x, y);
            }

            juce::Path fill = line;
            fill.lineTo(plot.getRight(), plot.getBottom());
            fill.lineTo(plot.getX(), plot.getBottom());
            fill.closeSubPath();

            juce::ColourGradient fg(col.withAlpha(0.24f), plot.getCentreX(), plot.getY(),
                                    col.withAlpha(0.02f), plot.getCentreX(), plot.getBottom(), false);
            g.setGradientFill(fg);
            g.fillPath(fill);

            g.setColour(col.withAlpha(0.28f));
            g.strokePath(line, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(col);
            g.strokePath(line, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };

        // Draw Secondary behind, Primary on top
        drawCurve(secCube, secFreq, secMorph, secX2, secLvl, secRev, cyan);
        drawCurve(priCube, priFreq, priMorph, priX2, priLvl, priRev, green);
    }

    UltraProteusAudioProcessor& processor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiveScopes)
};
