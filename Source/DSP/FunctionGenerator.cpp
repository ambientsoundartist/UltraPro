#include "FunctionGenerator.h"
#include <algorithm>
#include <cmath>

namespace up94 {

void FunctionGenerator::prepare(double sampleRate) noexcept {
    sr = std::max(8000.0, sampleRate);
    reset();
}

void FunctionGenerator::setSegment(int index, const FGSegment& seg) noexcept {
    if (index >= 0 && index < kNumSegments) {
        segments[index] = seg;
        segments[index].level = std::clamp(seg.level, -1.0f, 1.0f);
        segments[index].timeSeconds = std::clamp(seg.timeSeconds, 0.001f, 30.0f);
        segments[index].jumpTarget = std::clamp(seg.jumpTarget, 0, kNumSegments - 1);
        segments[index].jumpThreshold = std::clamp(seg.jumpThreshold, 0, 127);
    }
}

void FunctionGenerator::noteOn(int midiNote, int midiVelocity) noexcept {
    note = midiNote;
    velocity = midiVelocity;
    gateHeld = true;
    active = true;
    currentSeg = 0;
    phase = 0.0;
    startLevel = 0.0f;
    repeatCounts.fill(0);
}

void FunctionGenerator::noteOff() noexcept {
    gateHeld = false;
}

void FunctionGenerator::reset() noexcept {
    active = false;
    gateHeld = false;
    currentSeg = 0;
    phase = 0.0;
    startLevel = 0.0f;
    currentValue = 0.0f;
    repeatCounts.fill(0);
}

float FunctionGenerator::applyShape(float t, FGShape shape) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    switch (shape) {
        case FGShape::Linear:   return t;
        case FGShape::Exp1:     return t * t;
        case FGShape::Exp2:     return t * t * t;
        case FGShape::Log1:     return 1.0f - (1.0f - t) * (1.0f - t);
        case FGShape::Log2:     return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        case FGShape::SCurve:   return t * t * (3.0f - 2.0f * t);
        case FGShape::StepHold: return (t >= 1.0f) ? 1.0f : 0.0f;
        case FGShape::RandomJump: return t;
    }
    return t;
}

bool FunctionGenerator::shouldJump(const FGSegment& seg) noexcept {
    bool condMet = false;
    switch (seg.jumpCond) {
        case FGJumpCondition::None:                   return false;
        case FGJumpCondition::Always:                 condMet = true; break;
        case FGJumpCondition::IfVelocityLessThan:     condMet = (velocity < seg.jumpThreshold); break;
        case FGJumpCondition::IfVelocityGreaterThan:  condMet = (velocity > seg.jumpThreshold); break;
        case FGJumpCondition::IfKeyLessThan:          condMet = (note < seg.jumpThreshold); break;
        case FGJumpCondition::IfGateHeld:             condMet = gateHeld; break;
        case FGJumpCondition::IfGateReleased:         condMet = !gateHeld; break;
    }
    if (!condMet) return false;
    if (seg.maxRepeats > 0) {
        if (repeatCounts[currentSeg] >= seg.maxRepeats) return false;
        ++repeatCounts[currentSeg];
    }
    return true;
}

float FunctionGenerator::processSample() noexcept {
    if (!active) return currentValue;

    const auto& seg = segments[currentSeg];
    const double segSamples = std::max(1.0, static_cast<double>(seg.timeSeconds) * sr);
    phase += 1.0 / segSamples;

    const float shaped = applyShape(static_cast<float>(phase), seg.shape);
    if (seg.shape == FGShape::RandomJump && phase < (1.5 / segSamples)) {
        rngState = rngState * 1664525u + 1013904223u;
        const float r = (static_cast<float>((rngState >> 8) & 0xFFFF) / 32767.5f) - 1.0f;
        currentValue = r;
    } else {
        currentValue = startLevel + (seg.level - startLevel) * shaped;
    }

    if (phase >= 1.0) {
        startLevel = currentValue;
        phase = 0.0;
        if (shouldJump(seg)) {
            currentSeg = seg.jumpTarget;
        } else if (currentSeg + 1 < kNumSegments) {
            ++currentSeg;
        } else {
            active = false;
        }
    }

    return currentValue;
}

} // namespace up94
