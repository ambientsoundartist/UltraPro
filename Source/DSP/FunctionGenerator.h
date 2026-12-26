#pragma once

#include <array>
#include <cstdint>
#include <algorithm>

namespace up94 {

// E-mu UltraProteus (FI434 Rev. A) 8-Segment Function Generator.
// Matches hardware spec:
// - 4 Level Types: 0=Absolute, 1=Delta (d), 2=Random (r), 3=Random Delta (rd)
// - Level Value:   -127..+127
// - Time:          0..4095 ms
// - 63 Shapes:     MIDI 0..62 (Linear, Expo+1..7, Circ, Squeeze, Fast/Med/Slw, Bloom, ZigZag, Chaos, LinShfl, RandomA-Z)
// - 16 CondJumps:  0..15 with signed CondValue (+val: >, -val: < |val|) and DestSeg 0..7

enum class FGLevelType : uint8_t {
    Absolute = 0,
    Delta = 1,
    Random = 2,
    RandomDelta = 3,
    Count = 4
};

enum class FGCondJump : uint8_t {
    Never = 0,
    AlwaysEnd = 1,
    NoteOnEnd = 2,
    NoteOnImm = 3,
    NoteOffEnd = 4,
    NoteOffImm = 5,
    LFO1End = 6,
    LFO2End = 7,
    Footsw1End = 8,
    Footsw1Imm = 9,
    Footsw2End = 10,
    Footsw2Imm = 11,
    Footsw3End = 12,
    Footsw3Imm = 13,
    VelocityEnd = 14,
    KeyEnd = 15,
    Count = 16
};

struct FGSegment {
    FGLevelType levelType = FGLevelType::Absolute;
    int levelValue = 0;                 // -127 .. +127
    float timeMs = 150.0f;              // 0 .. 4095 ms
    int shape = 0;                      // 0 .. 62 (63 hardware shapes)
    FGCondJump condJump = FGCondJump::Never;
    int condValue = 0;                  // -127 .. +127 (+val: >, -val: < |val|)
    int destSeg = 0;                    // 0 .. 7
};

struct FGInputs {
    float lfo1 = 0.0f;                  // -1..+1
    float lfo2 = 0.0f;                  // -1..+1
    bool footsw1 = false;
    bool footsw2 = false;
    bool footsw3 = false;
};

class FunctionGenerator {
public:
    static constexpr int kNumSegments = 8;
    static constexpr int kNumShapes = 63;

    void prepare(double sampleRate) noexcept;
    void setSegment(int index, const FGSegment& seg) noexcept;
    const FGSegment& getSegment(int index) const noexcept { return segments[index & 7]; }

    void noteOn(int midiNote, int midiVelocity) noexcept;
    void noteOff() noexcept;
    void reset() noexcept;

    // Advance by one sample and return bipolar output (-1..+1)
    float processSample(const FGInputs& inputs = {}) noexcept;

    bool isActive() const noexcept { return active; }
    int getCurrentSegment() const noexcept { return currentSeg; }
    float getSegmentPhase() const noexcept { return static_cast<float>(std::clamp(phase, 0.0, 1.0)); }
    static float evaluateShapePreview(float t, int shapeIdx, int segIdx = 0) noexcept;

    static const char* levelTypeName(int idx) noexcept;
    static const char* shapeName(int idx) noexcept;
    static const char* condJumpName(int idx) noexcept;

private:
    float nextRandom01() noexcept;
    float resolveTargetLevel(const FGSegment& seg, float currentNorm) noexcept;
    float evaluateShape(float t, int shapeIdx, int segIdx) noexcept;
    bool checkCondition(const FGSegment& seg, const FGInputs& in, bool atEnd) const noexcept;
    void enterSegment(int segIdx, float fromValue) noexcept;

    double sr = 44100.0;
    std::array<FGSegment, kNumSegments> segments{};

    bool active = false;
    bool gateHeld = false;
    int currentSeg = 0;
    int note = 60;
    int velocity = 100;
    double phase = 0.0;
    float startLevel = 0.0f;
    float targetLevel = 0.0f;
    float currentValue = 0.0f;
    int immJumpGuard = 0;
    int lastStepIdx = -1;
    float heldRandomVal = 0.0f;
    uint32_t rngState = 0x5A3C9E1Du;
};

} // namespace up94
