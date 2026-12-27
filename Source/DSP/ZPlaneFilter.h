#pragma once

#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace up94 {

// One second-order section (biquad) parameterized in pole/zero space
// for smooth, stable morphing across the 2x2x2 Z-Plane Filter Cube
// (inspired by E-mu's ARMAdillo coefficient interpolation).
struct BiquadPoleZero {
    float b0 = 1.0f;
    float poleFreqHz = 1000.0f;
    float poleRadius = 0.0f;   // 0..0.994f
    float zeroFreqHz = 1000.0f;
    float zeroRadius = 0.0f;   // 0..0.994f
    float gain = 1.0f;
};

struct ZPlaneFrame {
    static constexpr int kNumSections = 7; // 14-pole filter (7 cascaded biquads)
    std::array<BiquadPoleZero, kNumSections> sections{};
};

// Matches UltraProteus Operation Manual SysEx transform types:
// 0 = 2-frame, 1 = 4-frame square, 2 = 6-frame phantom cube,
// 3 = 8-frame cube, 5 = 4-frame square gain-reduced.
enum class CubeTopology : uint8_t {
    TwoFrame = 0,
    FourFrameSquare = 1,
    SixFramePhantom = 2,
    EightFrameCube = 3,
    FourFrameGainReduced = 5
};

// 2x2x2 Filter Cube: 8 frames indexed [transform2:4][morph:2][freq:1]
struct ZPlaneCube {
    const char* name = "Init LP";
    const char* category = "Standard";
    const char* manualFamily = "F044-F069";
    CubeTopology topology = CubeTopology::EightFrameCube;
    std::array<ZPlaneFrame, 8> corners{};
    float outputTrim = 1.0f;
    float distortionDrive = 0.0f;
};

class ZPlaneFilter {
public:
    static constexpr int kNumSections = 7;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    void setCube(const ZPlaneCube* cube) noexcept { currentCube = cube; }

    // UltraProteus hardware rule (FI434 Rev. A):
    // Filter Level, Frequency Tracking (Transform 1), Transform 2, and Filter Reverse
    // are latched at Note-On.
    void setNoteOnParameters(float freqTrackingNorm,
                             float transform2Norm,
                             float filterLevelNorm = 1.0f,
                             bool reverse = false) noexcept;

    // Morph Offset is the ONLY filter coordinate modulated continuously in real time.
    void setMorphRealtime(float morphNorm) noexcept;

    // Convenience helper (updates all three coordinates directly).
    void setCoordinates(float freqNorm, float morphNorm, float transform2Norm) noexcept;

    void setReverse(bool reverse) noexcept { filterReverse = reverse; }
    bool isReversed() const noexcept { return filterReverse; }

    void setFilterLevel(float levelNorm) noexcept { filterLevel = std::clamp(levelNorm, 0.0f, 1.5f); }
    void setDrive(float driveLinear) noexcept { drive = std::clamp(driveLinear, 0.25f, 4.0f); }

    // Process one mono sample through all 7 cascaded biquads + safety soft clip
    float processSample(float input) noexcept;

    // Exact 14-pole magnitude response (dB) for animated UI visualization.
    static float computeMagnitudeDB(const ZPlaneCube* cube,
                                    float freqNorm,
                                    float morphNorm,
                                    float transform2Norm,
                                    bool reverse,
                                    float testFreqHz,
                                    double sampleRate,
                                    float filterLevelNorm = 1.0f) noexcept;

private:
    struct BiquadCoeffs {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
    };

    struct BiquadState {
        float z1 = 0.0f, z2 = 0.0f;
    };

    void updateCoeffsIfNeeded() noexcept;
    static BiquadPoleZero lerpSection(const BiquadPoleZero& a, const BiquadPoleZero& b, float t) noexcept;
    static BiquadPoleZero evalSection(const ZPlaneCube& cube, int sectionIdx,
                                      float fEff, float mEff, float t2Eff) noexcept;
    static BiquadCoeffs poleZeroToCoeffsStatic(const BiquadPoleZero& pz, double sampleRate) noexcept;
    BiquadCoeffs poleZeroToCoeffs(const BiquadPoleZero& pz) const noexcept;

    double sr = 44100.0;
    const ZPlaneCube* currentCube = nullptr;

    float freq = 0.5f;
    float morph = 0.0f;
    float transform2 = 0.0f;
    float filterLevel = 1.0f;
    bool filterReverse = false;

    float lastFreq = -1.0f;
    float lastMorph = -1.0f;
    float lastTransform2 = -1.0f;
    bool lastReverse = false;
    const ZPlaneCube* lastCube = nullptr;
    float drive = 1.0f;
    bool unityBypass = false;

    std::array<BiquadCoeffs, kNumSections> coeffs{};
    std::array<BiquadState, kNumSections> states{};
};

} // namespace up94
