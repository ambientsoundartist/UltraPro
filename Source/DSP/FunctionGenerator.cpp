#include "FunctionGenerator.h"
#include <cmath>

namespace up94 {

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
} // namespace

const char* FunctionGenerator::levelTypeName(int idx) noexcept {
    static const char* kNames[4] = { "Abs", "d (Delta)", "r (Rand)", "rd (RDelta)" };
    return kNames[std::clamp(idx, 0, 3)];
}

const char* FunctionGenerator::shapeName(int idx) noexcept {
    static const char* kShapes[63] = {
        "00 Linear",
        "01 Expo+1",  "02 Expo+2",  "03 Expo+3",  "04 Expo+4",  "05 Expo+5",  "06 Expo+6",  "07 Expo+7",
        "08 Circ1.4", "09 Circ1.6", "10 Circ1.8", "11 Circ1.16",
        "12 Squeeze",
        "13 FastLn1", "14 FastLn2", "15 FastLn3",
        "16 MedLn1",  "17 MedLn2",
        "18 SlwRmp1", "19 SlwRmp2",
        "20 Bloom",   "21 Bloom2",
        "22 Cr1.16R", "23 Cir1.8R", "24 Cir1.6R", "25 Cir1.4R",
        "26 SlwCrv1", "27 SlwCrv2",
        "28 DelayDC", "29 DCdelay",
        "30 Curve2X", "31 Curve2B", "32 Curve2C",
        "33 ZizZag1", "34 ZizZag2", "35 ZizZag3",
        "36 Chaos03", "37 Chaos06", "38 Chaos12", "39 Chaos16", "40 Chaos25", "41 Chaos33",
        "42 Chaos37", "43 Chaos50", "44 Chaos66", "45 Chaos75", "46 Chaos95", "47 Chaos99",
        "48 LinShfl", "49 LinShfl2",
        "50 RandomA", "51 RandomB", "52 RandomC", "53 RandomD", "54 RandomE", "55 RandomF",
        "56 RandomG", "57 RandomH", "58 RandomI", "59 RandomJ", "60 RandomK", "61 RandomL",
        "62 RandomZ"
    };
    return kShapes[std::clamp(idx, 0, 62)];
}

const char* FunctionGenerator::condJumpName(int idx) noexcept {
    static const char* kConds[16] = {
        "Never",      "AlwaysEnd",  "NoteOnEnd",  "NoteOnImm",
        "NoteOffEnd", "NoteOffImm", "LFO1End",    "LFO2End",
        "Footsw1End", "Footsw1Imm", "Footsw2End", "Footsw2Imm",
        "Footsw3End", "Footsw3Imm", "VelocityEnd","KeyEnd"
    };
    return kConds[std::clamp(idx, 0, 15)];
}

void FunctionGenerator::prepare(double sampleRate) noexcept {
    sr = std::max(8000.0, sampleRate);
    reset();
}

void FunctionGenerator::setSegment(int index, const FGSegment& seg) noexcept {
    segments[index & 7] = seg;
}

void FunctionGenerator::reset() noexcept {
    active = false;
    gateHeld = false;
    currentSeg = 0;
    phase = 0.0;
    startLevel = 0.0f;
    targetLevel = 0.0f;
    currentValue = 0.0f;
    immJumpGuard = 0;
    lastStepIdx = -1;
}

float FunctionGenerator::nextRandom01() noexcept {
    // Fast xorshift32 PRNG (deterministic, allocation-free, realtime-safe)
    uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = x;
    return static_cast<float>(x & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

float FunctionGenerator::resolveTargetLevel(const FGSegment& seg, float currentNorm) noexcept {
    const float v = std::clamp(seg.levelValue / 127.0f, -1.0f, 1.0f);
    switch (seg.levelType) {
        case FGLevelType::Absolute:
            return v;
        case FGLevelType::Delta:
            return std::clamp(currentNorm + v, -1.0f, 1.0f);
        case FGLevelType::Random: {
            const float r = nextRandom01();
            return std::clamp(v * r, -1.0f, 1.0f);
        }
        case FGLevelType::RandomDelta: {
            const float r = nextRandom01();
            return std::clamp(currentNorm + v * r, -1.0f, 1.0f);
        }
        default:
            return v;
    }
}

void FunctionGenerator::enterSegment(int segIdx, float fromValue) noexcept {
    currentSeg = segIdx & 7;
    phase = 0.0;
    startLevel = fromValue;
    targetLevel = resolveTargetLevel(segments[currentSeg], fromValue);
    lastStepIdx = -1;
    heldRandomVal = 0.0f;
}

void FunctionGenerator::noteOn(int midiNote, int midiVelocity) noexcept {
    note = std::clamp(midiNote, 0, 127);
    velocity = std::clamp(midiVelocity, 0, 127);
    // Mix note/velocity slightly into RNG seed so voices vary organically
    rngState = 0x5A3C9E1Du ^ (static_cast<uint32_t>(note) * 2654435761u) ^ (static_cast<uint32_t>(velocity) * 40503u);
    active = true;
    gateHeld = true;
    immJumpGuard = 0;
    currentValue = 0.0f;
    enterSegment(0, 0.0f);
}

void FunctionGenerator::noteOff() noexcept {
    gateHeld = false;
}

float FunctionGenerator::evaluateShape(float t, int shapeIdx, int segIdx) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    shapeIdx = std::clamp(shapeIdx, 0, 62);

    // 0: Linear
    if (shapeIdx == 0) return t;

    // 1..7: Expo+1 .. Expo+7 (convex exponential curves)
    if (shapeIdx <= 7) {
        const float p = 1.0f + static_cast<float>(shapeIdx) * 0.65f;
        return std::pow(t, p);
    }

    // 8..11: Circ1.4 .. Circ1.16 (concave circular quarter-arcs)
    if (shapeIdx <= 11) {
        const float k = 1.0f + static_cast<float>(shapeIdx - 7) * 0.55f;
        return 1.0f - std::pow(std::max(0.0f, 1.0f - t * t), 0.5f * k);
    }

    // 12: Squeeze (S-curve with compressed middle)
    if (shapeIdx == 12) {
        const float s = t * t * (3.0f - 2.0f * t);
        return s * s * (3.0f - 2.0f * s);
    }

    // 13..15: FastLn1..3 (fast initial rise then linear plateau)
    if (shapeIdx <= 15) {
        const float split = 0.2f + static_cast<float>(shapeIdx - 13) * 0.12f;
        return (t < split) ? (t / split) * 0.85f : 0.85f + ((t - split) / (1.0f - split)) * 0.15f;
    }

    // 16..17: MedLn1..2 (medium front-weighted linear kink)
    if (shapeIdx <= 17) {
        const float split = (shapeIdx == 16) ? 0.45f : 0.60f;
        return (t < split) ? (t / split) * 0.72f : 0.72f + ((t - split) / (1.0f - split)) * 0.28f;
    }

    // 18..19: SlwRmp1..2 (slow start ramp accelerating to end)
    if (shapeIdx <= 19) {
        const float split = (shapeIdx == 18) ? 0.60f : 0.75f;
        return (t < split) ? (t / split) * 0.22f : 0.22f + ((t - split) / (1.0f - split)) * 0.78f;
    }

    // 20..21: Bloom / Bloom2 (gentle overshoot swell settling to 1)
    if (shapeIdx <= 21) {
        const float amp = (shapeIdx == 20) ? 0.18f : 0.32f;
        return std::clamp(t + std::sin(kPi * t) * amp * (1.0f - 0.3f * t), -1.0f, 1.25f);
    }

    // 22..25: Cr1.16R .. Cir1.4R (reversed circular curves)
    if (shapeIdx <= 25) {
        const float k = 1.0f + static_cast<float>(25 - shapeIdx) * 0.55f;
        const float u = 1.0f - t;
        return std::pow(std::max(0.0f, 1.0f - u * u), 0.5f * k);
    }

    // 26..27: SlwCrv1..2 (gentle logarithmic ease-out)
    if (shapeIdx <= 27) {
        const float p = (shapeIdx == 26) ? 0.55f : 0.38f;
        return std::pow(t, p);
    }

    // 28: DelayDC (stay at start, step sharply at end)
    if (shapeIdx == 28) return (t < 0.92f) ? 0.0f : 1.0f;

    // 29: DCdelay (jump immediately to target, hold until end)
    if (shapeIdx == 29) return (t > 0.02f) ? 1.0f : 0.0f;

    // 30..32: Curve2X, Curve2B, Curve2C (double-arch S variations)
    if (shapeIdx <= 32) {
        const float freq = 1.0f + static_cast<float>(shapeIdx - 30) * 0.5f;
        return std::clamp(t + 0.22f * std::sin(kTwoPi * freq * t), 0.0f, 1.0f);
    }

    // 33..35: ZizZag1..3 (sawtooth/triangle oscillations along the ramp)
    if (shapeIdx <= 35) {
        const float cycles = static_cast<float>((shapeIdx - 32) * 3);
        const float tri = 2.0f * std::abs(2.0f * (t * cycles - std::floor(t * cycles + 0.5f))) - 1.0f;
        return std::clamp(t + tri * 0.35f * (1.0f - t * 0.25f), -0.5f, 1.25f);
    }

    // 36..47: Chaos03..Chaos99 (linear ramp with increasing random perturbation)
    if (shapeIdx <= 47) {
        static const float kChaosAmt[12] = {
            0.03f, 0.06f, 0.12f, 0.16f, 0.25f, 0.33f,
            0.37f, 0.50f, 0.66f, 0.75f, 0.95f, 0.99f
        };
        const int step = static_cast<int>(t * 16.0f);
        if (step != lastStepIdx) {
            lastStepIdx = step;
            heldRandomVal = (nextRandom01() * 2.0f - 1.0f) * kChaosAmt[shapeIdx - 36];
        }
        return std::clamp(t + heldRandomVal, -1.0f, 1.2f);
    }

    // 48..49: LinShfl / LinShfl2 (linear with stepped shuffle offsets)
    if (shapeIdx <= 49) {
        const int steps = (shapeIdx == 48) ? 8 : 16;
        const int s = static_cast<int>(t * static_cast<float>(steps));
        const float quantized = static_cast<float>(s) / static_cast<float>(steps);
        return std::clamp(quantized + ((s & 1) ? 0.10f : -0.10f), 0.0f, 1.0f);
    }

    // 50..61: RandomA..RandomL (stepped sample-and-hold random shapes at different densities)
    if (shapeIdx <= 61) {
        const int steps = 2 + (shapeIdx - 50) * 2;
        const int s = static_cast<int>(t * static_cast<float>(steps));
        if (s != lastStepIdx) {
            lastStepIdx = s;
            heldRandomVal = nextRandom01();
        }
        return heldRandomVal;
    }

    // 62: RandomZ (high-rate per-sample stepped noise seeded with segment index)
    (void)segIdx;
    return nextRandom01();
}

bool FunctionGenerator::checkCondition(const FGSegment& seg, const FGInputs& in, bool atEnd) const noexcept {
    auto cmpSigned = [](int value, int condVal) -> bool {
        if (condVal > 0) return value > condVal;
        if (condVal < 0) return value < std::abs(condVal);
        return true;
    };
    auto cmpLFO = [](int value, int condVal) -> bool {
        if (condVal > 0) return value >= condVal; // Manual p. 77: equal or greater than
        if (condVal < 0) return value < std::abs(condVal);
        return true;
    };

    switch (seg.condJump) {
        case FGCondJump::Never:       return false;
        case FGCondJump::AlwaysEnd:   return atEnd;
        case FGCondJump::NoteOnEnd:   return atEnd && gateHeld;
        case FGCondJump::NoteOnImm:   return gateHeld;
        case FGCondJump::NoteOffEnd:  return atEnd && !gateHeld;
        case FGCondJump::NoteOffImm:  return !gateHeld;
        case FGCondJump::LFO1End:     return atEnd && cmpLFO(static_cast<int>(std::round(in.lfo1 * 127.0f)), seg.condValue);
        case FGCondJump::LFO2End:     return atEnd && cmpLFO(static_cast<int>(std::round(in.lfo2 * 127.0f)), seg.condValue);
        case FGCondJump::Footsw1End:  return atEnd && in.footsw1;
        case FGCondJump::Footsw1Imm:  return in.footsw1;
        case FGCondJump::Footsw2End:  return atEnd && in.footsw2;
        case FGCondJump::Footsw2Imm:  return in.footsw2;
        case FGCondJump::Footsw3End:  return atEnd && in.footsw3;
        case FGCondJump::Footsw3Imm:  return in.footsw3;
        case FGCondJump::VelocityEnd: return atEnd && cmpSigned(velocity, seg.condValue);
        case FGCondJump::KeyEnd:      return atEnd && cmpSigned(note, seg.condValue);
        default:                      return false;
    }
}

float FunctionGenerator::processSample(const FGInputs& inputs) noexcept {
    if (!active) return currentValue;

    const auto& seg = segments[currentSeg];

    // Check immediate jumps (guarded against infinite 0-sample jump loops)
    if (immJumpGuard < 4 && checkCondition(seg, inputs, false)) {
        immJumpGuard++;
        enterSegment(seg.destSeg, currentValue);
    }

    const auto& activeSeg = segments[currentSeg];
    const double durSec = std::max(0.001, static_cast<double>(activeSeg.timeMs) * 0.001);
    phase += 1.0 / (durSec * sr);

    const float t = static_cast<float>(std::min(1.0, phase));
    const float shaped = evaluateShape(t, activeSeg.shape, currentSeg);
    currentValue = std::clamp(startLevel + (targetLevel - startLevel) * shaped, -1.0f, 1.0f);

    if (phase >= 1.0) {
        immJumpGuard = 0;
        if (checkCondition(activeSeg, inputs, true)) {
            enterSegment(activeSeg.destSeg, currentValue);
        } else if (currentSeg < kNumSegments - 1) {
            enterSegment(currentSeg + 1, currentValue);
        } else {
            // Segment 7 completed with no jump: hold final value until NoteOff/new NoteOn
            active = false;
        }
    }

    return currentValue;
}


float FunctionGenerator::evaluateShapePreview(float t, int shapeIdx, int segIdx) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    shapeIdx = std::clamp(shapeIdx, 0, 62);
    auto hash01 = [](uint32_t x) noexcept {
        x ^= x >> 16; x *= 0x7feb352du;
        x ^= x >> 15; x *= 0x846ca68bu;
        x ^= x >> 16;
        return static_cast<float>(x & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    };
    if (shapeIdx == 0) return t;
    if (shapeIdx <= 7) return std::pow(t, 1.0f + static_cast<float>(shapeIdx) * 0.65f);
    if (shapeIdx <= 11) {
        const float k = 1.0f + static_cast<float>(shapeIdx - 7) * 0.55f;
        return 1.0f - std::pow(std::max(0.0f, 1.0f - t * t), 0.5f * k);
    }
    if (shapeIdx == 12) {
        const float s1 = t * t * (3.0f - 2.0f * t);
        return s1 * s1 * (3.0f - 2.0f * s1);
    }
    if (shapeIdx <= 15) {
        const float split = 0.2f + static_cast<float>(shapeIdx - 13) * 0.12f;
        return (t < split) ? (t / split) * 0.85f : 0.85f + ((t - split) / (1.0f - split)) * 0.15f;
    }
    if (shapeIdx <= 17) {
        const float split = (shapeIdx == 16) ? 0.45f : 0.60f;
        return (t < split) ? (t / split) * 0.72f : 0.72f + ((t - split) / (1.0f - split)) * 0.28f;
    }
    if (shapeIdx <= 19) {
        const float split = (shapeIdx == 18) ? 0.60f : 0.75f;
        return (t < split) ? (t / split) * 0.22f : 0.22f + ((t - split) / (1.0f - split)) * 0.78f;
    }
    if (shapeIdx <= 21) {
        const float amp = (shapeIdx == 20) ? 0.18f : 0.32f;
        return std::clamp(t + std::sin(kPi * t) * amp * (1.0f - 0.3f * t), -1.0f, 1.25f);
    }
    if (shapeIdx <= 25) {
        const float k = 1.0f + static_cast<float>(25 - shapeIdx) * 0.55f;
        const float u = 1.0f - t;
        return std::pow(std::max(0.0f, 1.0f - u * u), 0.5f * k);
    }
    if (shapeIdx <= 27) return std::pow(t, (shapeIdx == 26) ? 0.55f : 0.38f);
    if (shapeIdx == 28) return (t < 0.92f) ? 0.0f : 1.0f;
    if (shapeIdx == 29) return (t > 0.02f) ? 1.0f : 0.0f;
    if (shapeIdx <= 32) {
        const float freq = 1.0f + static_cast<float>(shapeIdx - 30) * 0.5f;
        return std::clamp(t + 0.22f * std::sin(kTwoPi * freq * t), 0.0f, 1.0f);
    }
    if (shapeIdx <= 35) {
        const float cycles = static_cast<float>((shapeIdx - 32) * 3);
        const float tri = 2.0f * std::abs(2.0f * (t * cycles - std::floor(t * cycles + 0.5f))) - 1.0f;
        return std::clamp(t + tri * 0.35f * (1.0f - t * 0.25f), -0.5f, 1.25f);
    }
    if (shapeIdx <= 47) {
        static const float kChaosAmt[12] = {
            0.03f, 0.06f, 0.12f, 0.16f, 0.25f, 0.33f,
            0.37f, 0.50f, 0.66f, 0.75f, 0.95f, 0.99f
        };
        const uint32_t step = static_cast<uint32_t>(t * 16.0f);
        const float r = (hash01(step * 747796405u + static_cast<uint32_t>(segIdx * 131 + shapeIdx * 17)) * 2.0f - 1.0f) * kChaosAmt[shapeIdx - 36];
        return std::clamp(t + r, -1.0f, 1.2f);
    }
    if (shapeIdx <= 49) {
        const int steps = (shapeIdx == 48) ? 8 : 16;
        const int st = static_cast<int>(t * static_cast<float>(steps));
        const float q = static_cast<float>(st) / static_cast<float>(steps);
        return std::clamp(q + ((st & 1) ? 0.10f : -0.10f), 0.0f, 1.0f);
    }
    if (shapeIdx <= 61) {
        const int steps = 2 + (shapeIdx - 50) * 2;
        const uint32_t st = static_cast<uint32_t>(t * static_cast<float>(steps));
        return hash01(st * 2654435761u + static_cast<uint32_t>(segIdx * 97 + shapeIdx * 31));
    }
    // 62: Smooth random-ish preview arc
    return 0.5f - 0.5f * std::cos(kPi * t);
}

} // namespace up94
