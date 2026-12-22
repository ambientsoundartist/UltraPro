#pragma once

#include <array>
#include <cstdint>

namespace up94 {

// E-mu UltraProteus / Morpheus 8-Segment Function Generator.
// Each segment has independent target Level, Time, Shape curve,
// and optional conditional Jump/Loop target.
enum class FGShape : uint8_t {
    Linear = 0,
    Exp1,
    Exp2,
    Log1,
    Log2,
    SCurve,
    StepHold,
    RandomJump
};

enum class FGJumpCondition : uint8_t {
    None = 0,
    Always,
    IfVelocityLessThan,
    IfVelocityGreaterThan,
    IfKeyLessThan,
    IfGateHeld,
    IfGateReleased
};

struct FGSegment {
    float level = 0.0f;              // -1.0 .. +1.0
    float timeSeconds = 0.15f;       // 0.001 .. 30.0
    FGShape shape = FGShape::Linear;
    FGJumpCondition jumpCond = FGJumpCondition::None;
    int jumpTarget = 0;              // 0..7
    int jumpThreshold = 64;          // 0..127 MIDI velocity/key
    int maxRepeats = 0;              // 0 = infinite loop (while condition holds)
};

class FunctionGenerator {
public:
    static constexpr int kNumSegments = 8;

    void prepare(double sampleRate) noexcept;
    void setSegment(int index, const FGSegment& seg) noexcept;
    const FGSegment& getSegment(int index) const noexcept { return segments[index & 7]; }

    void noteOn(int midiNote, int midiVelocity) noexcept;
    void noteOff() noexcept;
    void reset() noexcept;

    // Advance by one sample and return bipolar output (-1..+1)
    float processSample() noexcept;
    bool isActive() const noexcept { return active; }
    int getCurrentSegment() const noexcept { return currentSeg; }

private:
    static float applyShape(float t, FGShape shape) noexcept;
    bool shouldJump(const FGSegment& seg) noexcept;

    double sr = 44100.0;
    std::array<FGSegment, kNumSegments> segments{};

    bool active = false;
    bool gateHeld = false;
    int currentSeg = 0;
    int note = 60;
    int velocity = 100;
    double phase = 0.0;
    float startLevel = 0.0f;
    float currentValue = 0.0f;
    std::array<int, kNumSegments> repeatCounts{};
    uint32_t rngState = 0x12345678u;
};

} // namespace up94
