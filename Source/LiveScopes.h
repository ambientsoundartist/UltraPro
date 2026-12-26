#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "DSP/FunctionGenerator.h"
#include <array>
#include <cmath>
#include <algorithm>

// Pure procedural recessed CRT/LCD hardware displays (v0.9.2):
// Top Row:    1. Live Output Oscilloscope   |   2. Live Envelopes (PRI / SEC / AUX)
// Middle Row: 3. Live Animated FG 1 (8-Seg) |   4. Live Animated FG 2 (8-Seg)
// Bottom Row: 5. Dual 14-Pole Z-Plane Filter Frequency Response (20 Hz - 18 kHz)
class LiveScopes : public juce::Component {
public:
    explicit LiveScopes(UltraProteusAudioProcessor& p) : processor(p) {
        setOpaque(false);
    }

    void paint(juce::Graphics& g) override {
        const auto& tel = processor.getScopeTelemetry();
        auto& apvts = processor.getAPVTS();
        auto loadF = [&](const char* id) { return apvts.getRawParameterValue(id)->load(); };
        auto loadStr = [&](const juce::String& id) { return apvts.getRawParameterValue(id)->load(); };

        const float w = static_cast<float>(getWidth());
        const float h = static_cast<float>(getHeight());
        const float gap = 12.0f;
        const float topH = 128.0f;
        const float fgH = 160.0f;
        const float halfW = (w - gap) * 0.5f;

        // 1. Top Row: Oscilloscope (left) & Envelopes (right)
        drawOscilloscope(g, { 0.0f, 0.0f, halfW, topH }, tel);
        drawEnvelopesOnly(g, { halfW + gap, 0.0f, halfW, topH }, tel, loadF);

        // 2. Middle Row: Live Animated 8-Segment Function Generators (FG 1 & FG 2)
        const float fgY = topH + gap;
        drawFGScope(g, { 0.0f, fgY, halfW, fgH }, "FG 1  //  8-SEGMENT TRACE", "fg1_",
                    juce::Colour(0xff76f51b),
                    tel.fg1.load(std::memory_order_relaxed),
                    tel.fg1Seg.load(std::memory_order_relaxed),
                    tel.fg1Phase.load(std::memory_order_relaxed),
                    tel.fg1Active.load(std::memory_order_relaxed),
                    loadStr);

        drawFGScope(g, { halfW + gap, fgY, halfW, fgH }, "FG 2  //  8-SEGMENT TRACE", "fg2_",
                    juce::Colour(0xff5cc9f5),
                    tel.fg2.load(std::memory_order_relaxed),
                    tel.fg2Seg.load(std::memory_order_relaxed),
                    tel.fg2Phase.load(std::memory_order_relaxed),
                    tel.fg2Active.load(std::memory_order_relaxed),
                    loadStr);

        // 3. Bottom Row: Compact Dual 14-Pole Z-Plane Filter Response
        const float filtY = fgY + fgH + gap;
        drawDualFilterDisplay(g, { 0.0f, filtY, w, std::max(80.0f, h - filtY) }, tel, loadF);
    }

private:
    static void drawScreenFrame(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent) {
        g.setColour(juce::Colour(0xff0b0d0a));
        g.fillRoundedRectangle(r, 6.0f);
        juce::ColourGradient grad(juce::Colour(0xff132210), r.getCentreX(), r.getCentreY(),
                                  juce::Colour(0xff070a06), r.getX(), r.getBottom(), true);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r.reduced(2.0f), 4.5f);

        g.setColour(juce::Colour(0xff2d3339));
        g.drawRoundedRectangle(r, 6.0f, 1.2f);
        g.setColour(juce::Colour(0x28ffffff));
        g.drawRoundedRectangle(r.reduced(1.5f), 5.0f, 0.7f);

        g.setColour(accent);
        g.fillRect(r.getX() + 10.0f, r.getY() + 7.0f, 3.0f, 10.0f);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(title, static_cast<int>(r.getX() + 18.0f), static_cast<int>(r.getY() + 5.0f),
                   static_cast<int>(r.getWidth() - 140.0f), 14, juce::Justification::centredLeft);
    }

    static void drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> bounds, const ScopeTelemetry& tel) {
        const juce::Colour green(0xff76f51b);
        drawScreenFrame(g, bounds, "LIVE OSCILLOSCOPE", green);

        const int activeVoices = tel.activeVoices.load(std::memory_order_relaxed);
        g.setColour(activeVoices > 0 ? green : juce::Colour(0xff5e7a4d));
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.drawText("VOICES: " + juce::String(activeVoices),
                   static_cast<int>(bounds.getRight() - 92.0f), static_cast<int>(bounds.getY() + 5.0f),
                   82, 14, juce::Justification::centredRight);

        const auto plot = bounds.reduced(10.0f, 22.0f).translated(0.0f, 5.0f);

        g.setColour(juce::Colour(0x1f76f51b));
        for (int i = 1; i < 8; ++i) {
            const float gx = plot.getX() + plot.getWidth() * (i / 8.0f);
            g.drawVerticalLine(static_cast<int>(gx), plot.getY(), plot.getBottom());
        }
        for (int j = 1; j < 4; ++j) {
            const float gy = plot.getY() + plot.getHeight() * (j / 4.0f);
            g.drawHorizontalLine(static_cast<int>(gy), plot.getX(), plot.getRight());
        }
        g.setColour(juce::Colour(0x4076f51b));
        g.drawHorizontalLine(static_cast<int>(plot.getCentreY()), plot.getX(), plot.getRight());

        constexpr int N = ScopeTelemetry::kRingSize;
        const int wp = tel.writePos.load(std::memory_order_acquire);
        std::array<float, N> samples{};
        float peak = 0.0f;
        for (int i = 0; i < N; ++i) {
            const float v = tel.ring[(wp + i) & (N - 1)].load(std::memory_order_relaxed);
            samples[i] = v;
            peak = std::max(peak, std::abs(v));
        }

        int trig = 0;
        for (int i = 1; i < N / 3; ++i) {
            if (samples[i - 1] <= 0.0f && samples[i] > 0.0f) {
                trig = i;
                break;
            }
        }
        const int dispN = N - trig;
        const float autoGain = (peak > 0.008f) ? std::clamp(0.84f / peak, 1.0f, 8.0f) : 1.0f;

        juce::Path wave;
        for (int i = 0; i < dispN; ++i) {
            const float sm = std::clamp(samples[trig + i] * autoGain, -1.0f, 1.0f);
            const float x = plot.getX() + (static_cast<float>(i) / std::max(1, dispN - 1)) * plot.getWidth();
            const float y = plot.getCentreY() - sm * (plot.getHeight() * 0.45f);
            if (i == 0) wave.startNewSubPath(x, y);
            else wave.lineTo(x, y);
        }

        g.setColour(green.withAlpha(0.28f));
        g.strokePath(wave, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(green);
        g.strokePath(wave, juce::PathStrokeType(1.75f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(juce::Colour(0xff84a86e));
        g.setFont(juce::FontOptions(8.5f));
        g.drawText("PK: " + juce::String(peak, 2) + "   |   x" + juce::String(autoGain, 1),
                   static_cast<int>(plot.getX()), static_cast<int>(plot.getBottom() + 1.0f),
                   130, 12, juce::Justification::centredLeft);
    }

    template <typename LoadFn>
    static void drawEnvelopesOnly(juce::Graphics& g, juce::Rectangle<float> bounds,
                                  const ScopeTelemetry& tel, LoadFn&& loadF) {
        const juce::Colour cyan(0xff5cc9f5);
        const juce::Colour green(0xff76f51b);
        const juce::Colour amber(0xffffb83d);
        drawScreenFrame(g, bounds, "LIVE ENVELOPES  (PRI / SEC / AUX)", cyan);

        const auto area = bounds.reduced(10.0f, 22.0f).translated(0.0f, 6.0f);
        const float envRowH = area.getHeight() / 3.0f;
        const float meterW = 64.0f;
        const float curveW = area.getWidth() - meterW - 10.0f;

        auto drawEnvRow = [&](int rowIdx, const char* label, juce::Colour col,
                              float dly01, float a01, float h01, float d01, float s01, float r01,
                              float liveLevel, int stageIdx, float stageProg) {
            const float y0 = area.getY() + rowIdx * envRowH;
            const juce::Rectangle<float> cr(area.getX(), y0, curveW, envRowH - 4.0f);

            g.setColour(juce::Colour(0x1effffff));
            g.drawHorizontalLine(static_cast<int>(cr.getBottom()), cr.getX(), cr.getRight());

            g.setColour(col);
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.drawText(label, static_cast<int>(cr.getX() + 2.0f), static_cast<int>(cr.getY() + 2.0f),
                       34, 14, juce::Justification::centredLeft);

            const float padL = 36.0f;
            const float span = cr.getWidth() - padL - 4.0f;
            const float wDly = dly01 * 0.14f * span;
            const float wA   = (0.04f + a01 * 0.22f) * span;
            const float wH   = (h01 * 0.14f) * span;
            const float wD   = (0.04f + d01 * 0.22f) * span;
            const float wR   = (0.04f + r01 * 0.22f) * span;
            const float wS   = std::max(8.0f, span - (wDly + wA + wH + wD + wR));

            const float x0 = cr.getX() + padL;
            const float x1 = x0 + wDly;
            const float x2 = x1 + wA;
            const float x3 = x2 + wH;
            const float x4 = x3 + wD;
            const float x5 = x4 + wS;
            const float x6 = x5 + wR;

            const float baseY = cr.getBottom() - 2.0f;
            const float topY  = cr.getY() + 3.0f;
            const float susY  = baseY - std::clamp(s01, 0.0f, 1.0f) * (baseY - topY);

            // Highlight active ADSR/DAHDSR stage column
            if (stageIdx >= 1 && stageIdx <= 6) {
                const float stL[6] = { x0, x1, x2, x3, x4, x5 };
                const float stR[6] = { x1, x2, x3, x4, x5, x6 };
                const float hlX = stL[stageIdx - 1];
                const float hlW = std::max(2.0f, stR[stageIdx - 1] - hlX);
                g.setColour(col.withAlpha(0.14f));
                g.fillRect(hlX, topY, hlW, baseY - topY);
            }

            // Segment boundary dividers
            g.setColour(col.withAlpha(0.22f));
            for (float dx : { x1, x2, x3, x4, x5 }) {
                if (dx > x0 + 1.0f && dx < x6 - 1.0f)
                    g.drawVerticalLine(static_cast<int>(dx), topY, baseY);
            }

            juce::Path p;
            p.startNewSubPath(x0, baseY);
            p.lineTo(x1, baseY);
            p.lineTo(x2, topY);
            p.lineTo(x3, topY);
            p.lineTo(x4, susY);
            p.lineTo(x5, susY);
            p.lineTo(x6, baseY);

            juce::Path fill = p;
            fill.lineTo(x0, baseY);
            fill.closeSubPath();
            g.setColour(col.withAlpha(0.14f));
            g.fillPath(fill);
            g.setColour(col.withAlpha(0.92f));
            g.strokePath(p, juce::PathStrokeType(1.4f));

            // Glowing phosphor playhead & dot on active stage
            if (stageIdx >= 1 && stageIdx <= 6) {
                const float pr = std::clamp(stageProg, 0.0f, 1.0f);
                const float stL[6] = { x0, x1, x2, x3, x4, x5 };
                const float stR[6] = { x1, x2, x3, x4, x5, x6 };
                const float px = stL[stageIdx - 1] + pr * (stR[stageIdx - 1] - stL[stageIdx - 1]);
                const float py = baseY - std::clamp(liveLevel, 0.0f, 1.0f) * (baseY - topY);
                g.setColour(juce::Colours::white.withAlpha(0.42f));
                g.drawVerticalLine(static_cast<int>(px), topY, baseY);
                g.setColour(col.withAlpha(0.38f));
                g.fillEllipse(px - 6.0f, py - 6.0f, 12.0f, 12.0f);
                g.setColour(juce::Colours::white);
                g.fillEllipse(px - 2.3f, py - 2.3f, 4.6f, 4.6f);
            }

            const juce::Rectangle<float> bar(area.getX() + curveW + 10.0f, y0 + (envRowH - 15.0f) * 0.5f, meterW, 11.0f);
            g.setColour(juce::Colour(0xff181c1a));
            g.fillRoundedRectangle(bar, 2.0f);
            const float lv = std::clamp(liveLevel, 0.0f, 1.0f);
            if (lv > 0.005f) {
                g.setColour(col.withAlpha(0.88f));
                g.fillRoundedRectangle(bar.getX() + 1.0f, bar.getY() + 1.0f,
                                       (bar.getWidth() - 2.0f) * lv, bar.getHeight() - 2.0f, 1.5f);
            }
            g.setColour(col.withAlpha(0.35f));
            g.drawRoundedRectangle(bar, 2.0f, 0.8f);
        };

        drawEnvRow(0, "PRI", green, 0.0f,
                   loadF("priA") / 99.0f, loadF("priH") / 99.0f, loadF("priD") / 99.0f,
                   loadF("priS") / 99.0f, loadF("priR") / 99.0f,
                   tel.priEnv.load(std::memory_order_relaxed),
                   tel.priEnvStage.load(std::memory_order_relaxed),
                   tel.priEnvProg.load(std::memory_order_relaxed));

        drawEnvRow(1, "SEC", cyan, 0.0f,
                   loadF("secA") / 99.0f, loadF("secH") / 99.0f, loadF("secD") / 99.0f,
                   loadF("secS") / 99.0f, loadF("secR") / 99.0f,
                   tel.secEnv.load(std::memory_order_relaxed),
                   tel.secEnvStage.load(std::memory_order_relaxed),
                   tel.secEnvProg.load(std::memory_order_relaxed));

        drawEnvRow(2, "AUX", amber, loadF("auxDelay") / 127.0f,
                   loadF("auxA") / 99.0f, loadF("auxH") / 99.0f, loadF("auxD") / 99.0f,
                   loadF("auxS") / 99.0f, loadF("auxR") / 99.0f,
                   std::abs(tel.auxEnv.load(std::memory_order_relaxed)),
                   tel.auxEnvStage.load(std::memory_order_relaxed),
                   tel.auxEnvProg.load(std::memory_order_relaxed));
    }

    template <typename LoadStrFn>
    static void drawFGScope(juce::Graphics& g, juce::Rectangle<float> bounds,
                            const char* title, const char* pfx, juce::Colour col,
                            float liveVal, int activeSeg, float activePhase, bool isActive,
                            LoadStrFn&& loadStr) {
        drawScreenFrame(g, bounds, title, col);

        // Read all 8 segment configurations live from APVTS
        struct SegView { int type; int lvl; float ms; int shape; int cnd; int dst; };
        std::array<SegView, 8> segs{};
        float totalW = 0.0f;
        std::array<float, 8> segWidths{};

        for (int s = 0; s < 8; ++s) {
            const juce::String k = juce::String(pfx) + juce::String(s);
            segs[s].type  = static_cast<int>(loadStr(k + "Typ"));
            segs[s].lvl   = static_cast<int>(loadStr(k + "Lvl"));
            segs[s].ms    = loadStr(k + "Ms");
            segs[s].shape = static_cast<int>(loadStr(k + "Shp"));
            segs[s].cnd   = static_cast<int>(loadStr(k + "Cnd"));
            segs[s].dst   = static_cast<int>(loadStr(k + "Dst"));
            // Perceptual compressed time width so fast & slow segments are all clearly visible
            segWidths[s] = std::max(0.35f, std::sqrt(std::max(10.0f, segs[s].ms) / 100.0f));
            totalW += segWidths[s];
        }

        const int clampedSeg = std::clamp(activeSeg, 0, 7);
        const char* curShapeName = up94::FunctionGenerator::shapeName(segs[clampedSeg].shape);

        // Top-right live readout: active segment, shape name, and live bipolar output
        g.setColour(isActive ? col : col.withAlpha(0.62f));
        g.setFont(juce::FontOptions(8.7f, juce::Font::bold));
        const juce::String status = "S" + juce::String(clampedSeg + 1) + ": " + juce::String(curShapeName)
                                  + "  |  " + (liveVal >= 0.0f ? "+" : "") + juce::String(liveVal, 2);
        g.drawText(status, static_cast<int>(bounds.getRight() - 210.0f), static_cast<int>(bounds.getY() + 5.0f),
                   200, 14, juce::Justification::centredRight);

        const auto plot = bounds.reduced(14.0f, 24.0f).translated(6.0f, 4.0f);
        const float midY = plot.getCentreY();
        const float ampY = plot.getHeight() * 0.44f;

        // Bipolar grid (+1, 0, -1)
        g.setColour(col.withAlpha(0.16f));
        g.drawHorizontalLine(static_cast<int>(midY - ampY), plot.getX(), plot.getRight());
        g.drawHorizontalLine(static_cast<int>(midY + ampY), plot.getX(), plot.getRight());
        g.setColour(col.withAlpha(0.34f));
        g.drawHorizontalLine(static_cast<int>(midY), plot.getX(), plot.getRight());

        g.setColour(col.withAlpha(0.55f));
        g.setFont(juce::FontOptions(7.5f));
        g.drawText("+1", static_cast<int>(plot.getX() - 16.0f), static_cast<int>(midY - ampY - 5.0f), 14, 10, juce::Justification::centredRight);
        g.drawText("0",  static_cast<int>(plot.getX() - 16.0f), static_cast<int>(midY - 5.0f),        14, 10, juce::Justification::centredRight);
        g.drawText("-1", static_cast<int>(plot.getX() - 16.0f), static_cast<int>(midY + ampY - 5.0f), 14, 10, juce::Justification::centredRight);

        // Compute segment target levels (Abs, Delta, Rand preview, RandDelta preview)
        std::array<float, 8> startLv{};
        std::array<float, 8> endLv{};
        float curLv = 0.0f;
        for (int s = 0; s < 8; ++s) {
            startLv[s] = curLv;
            const float norm = static_cast<float>(segs[s].lvl) / 127.0f;
            if (segs[s].type == 0)      curLv = std::clamp(norm, -1.0f, 1.0f);            // Abs
            else if (segs[s].type == 1) curLv = std::clamp(curLv + norm, -1.0f, 1.0f);    // Delta
            else if (segs[s].type == 2) curLv = std::clamp(norm * 0.85f, -1.0f, 1.0f);    // Random preview
            else                        curLv = std::clamp(curLv + norm * 0.65f, -1.0f, 1.0f); // Random Delta preview
            endLv[s] = curLv;
        }

        // Draw all 8 segments using exact 63-shape curve math
        juce::Path curve;
        float x = plot.getX();
        float playX = x;
        float playY = midY;

        for (int s = 0; s < 8; ++s) {
            const float sw = (segWidths[s] / totalW) * plot.getWidth();
            const float x0 = x;
            const float x1 = x + sw;

            // Active segment subtle highlight column
            if (isActive && s == clampedSeg) {
                g.setColour(col.withAlpha(0.11f));
                g.fillRect(x0, plot.getY(), sw, plot.getHeight());
            }

            // Segment boundary divider
            if (s > 0) {
                g.setColour(col.withAlpha(0.20f));
                g.drawVerticalLine(static_cast<int>(x0), plot.getY(), plot.getBottom());
            }

            // Sample exact shape curve
            constexpr int kSub = 20;
            for (int k = 0; k <= kSub; ++k) {
                const float t = static_cast<float>(k) / kSub;
                const float shaped = up94::FunctionGenerator::evaluateShapePreview(t, segs[s].shape, s);
                const float lv = std::clamp(startLv[s] + (endLv[s] - startLv[s]) * shaped, -1.0f, 1.0f);
                const float px = x0 + t * sw;
                const float py = midY - lv * ampY;
                if (s == 0 && k == 0) curve.startNewSubPath(px, py);
                else curve.lineTo(px, py);
            }

            // Segment label + optional conditional jump arrow tag
            g.setColour((isActive && s == clampedSeg) ? col : col.withAlpha(0.60f));
            g.setFont(juce::FontOptions(7.5f, (isActive && s == clampedSeg) ? juce::Font::bold : juce::Font::plain));
            g.drawText("S" + juce::String(s + 1), static_cast<int>(x0 + 1.0f), static_cast<int>(plot.getBottom() + 1.0f),
                       static_cast<int>(std::max(14.0f, sw - 2.0f)), 11, juce::Justification::centred);

            if (segs[s].cnd != 0 && sw > 26.0f) {
                g.setColour(juce::Colour(0xffffb83d).withAlpha(0.85f));
                g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
                g.drawText("->S" + juce::String(segs[s].dst + 1),
                           static_cast<int>(x0 + 1.0f), static_cast<int>(plot.getY() - 1.0f),
                           static_cast<int>(sw - 2.0f), 10, juce::Justification::centred);
            }

            if (s == clampedSeg) {
                const float pNorm = std::clamp(activePhase, 0.0f, 1.0f);
                playX = x0 + pNorm * sw;
                playY = midY - std::clamp(liveVal, -1.0f, 1.0f) * ampY;
            }
            x = x1;
        }

        // Glow + crisp curve stroke
        g.setColour(col.withAlpha(0.24f));
        g.strokePath(curve, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(col);
        g.strokePath(curve, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Animated live playhead cursor & phosphor dot
        if (isActive) {
            g.setColour(juce::Colours::white.withAlpha(0.45f));
            g.drawVerticalLine(static_cast<int>(playX), plot.getY(), plot.getBottom());
            g.setColour(col.withAlpha(0.35f));
            g.fillEllipse(playX - 7.5f, playY - 7.5f, 15.0f, 15.0f);
            g.setColour(juce::Colours::white);
            g.fillEllipse(playX - 3.0f, playY - 3.0f, 6.0f, 6.0f);
        }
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

        g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
        const juce::String pName = (priCube != nullptr) ? juce::String(priCube->name) : "None";
        const juce::String sName = (secCube != nullptr) ? juce::String(secCube->name) : "None";
        g.setColour(green);
        g.drawText("PRI: " + pName + "  M=" + juce::String(priMorph, 2) + (priRev ? " [REV]" : ""),
                   static_cast<int>(bounds.getRight() - 448.0f), static_cast<int>(bounds.getY() + 5.0f),
                   214, 14, juce::Justification::centredRight);
        g.setColour(cyan);
        g.drawText("SEC: " + sName + "  M=" + juce::String(secMorph, 2) + (secRev ? " [REV]" : ""),
                   static_cast<int>(bounds.getRight() - 226.0f), static_cast<int>(bounds.getY() + 5.0f),
                   214, 14, juce::Justification::centredRight);

        const auto plot = bounds.reduced(34.0f, 20.0f).translated(6.0f, 4.0f);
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

        const float fTicks[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
        const char* fLbls[]  = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
        g.setFont(juce::FontOptions(8.0f));
        for (int i = 0; i < 8; ++i) {
            const float x = freqToX(fTicks[i]);
            g.setColour(juce::Colour(0x1f76f51b));
            g.drawVerticalLine(static_cast<int>(x), plot.getY(), plot.getBottom());
            g.setColour(juce::Colour(0xff6b8c58));
            g.drawText(fLbls[i], static_cast<int>(x - 16.0f), static_cast<int>(plot.getBottom() + 1.0f),
                       32, 11, juce::Justification::centred);
        }

        const float dbTicks[] = { -36.0f, -18.0f, 0.0f, 18.0f };
        for (float db : dbTicks) {
            const float y = dbToY(db);
            g.setColour(db == 0.0f ? juce::Colour(0x4576f51b) : juce::Colour(0x1c76f51b));
            g.drawHorizontalLine(static_cast<int>(y), plot.getX(), plot.getRight());
            g.setColour(juce::Colour(0xff6b8c58));
            g.drawText((db > 0 ? "+" : "") + juce::String(static_cast<int>(db)),
                       static_cast<int>(plot.getX() - 28.0f), static_cast<int>(y - 5.0f),
                       24, 10, juce::Justification::centredRight);
        }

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

            juce::ColourGradient fg(col.withAlpha(0.22f), plot.getCentreX(), plot.getY(),
                                    col.withAlpha(0.02f), plot.getCentreX(), plot.getBottom(), false);
            g.setGradientFill(fg);
            g.fillPath(fill);

            g.setColour(col.withAlpha(0.26f));
            g.strokePath(line, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(col);
            g.strokePath(line, juce::PathStrokeType(1.75f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };

        drawCurve(secCube, secFreq, secMorph, secX2, secLvl, secRev, cyan);
        drawCurve(priCube, priFreq, priMorph, priX2, priLvl, priRev, green);
    }

    UltraProteusAudioProcessor& processor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiveScopes)
};
