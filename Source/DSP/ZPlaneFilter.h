#pragma once

#include <array>
#include <cmath>
#include <algorithm>

namespace up94 {

// One second-order section (biquad) parameterized in pole/zero space
// for smooth, stable morphing across the 2x2x2 Z-Plane Filter Cube
// (inspired by E-mu's ARMAdillo coefficient interpolation).
struct BiquadPoleZero {
    float b0 = 1.0f;
    float poleFreqHz = 1000.0f;
    float poleRadius = 0.0f;   // 0..0.995f
    float zeroFreqHz = 1000.0f;
    float zeroRadius = 0.0f;   // 0..0.995f
    float gain = 1.0f;
};

struct ZPlaneFrame {
    static constexpr int kNumSections = 7; // 14-pole filter (7 cascaded biquads)
    std::array<BiquadPoleZero, kNumSections> sections{};
};

// 2x2x2 Filter Cube: 8 frames indexed [transform2][morph][freq]
struct ZPlaneCube {
    const char* name = "Init LP";
    const char* category = "Standard";
    std::array<ZPlaneFrame, 8> corners{};
    float outputTrim = 1.0f;
};

class ZPlaneFilter {
public:
    static constexpr int kNumSections = 7;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    void setCube(const ZPlaneCube* cube) noexcept { currentCube = cube; }
    void setCoordinates(float freqNorm, float morphNorm, float transform2Norm) noexcept;
    void setDrive(float driveLinear) noexcept { drive = std::clamp(driveLinear, 0.25f, 4.0f); }

    // Process one mono sample through all 7 cascaded biquads + safety soft clip
    float processSample(float input) noexcept;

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
    BiquadCoeffs poleZeroToCoeffs(const BiquadPoleZero& pz) const noexcept;

    double sr = 44100.0;
    const ZPlaneCube* currentCube = nullptr;

    float freq = 0.5f;
    float morph = 0.0f;
    float transform2 = 0.0f;
    float lastFreq = -1.0f;
    float lastMorph = -1.0f;
    float lastTransform2 = -1.0f;
    const ZPlaneCube* lastCube = nullptr;
    float drive = 1.0f;

    std::array<BiquadCoeffs, kNumSections> coeffs{};
    std::array<BiquadState, kNumSections> states{};
};

} // namespace up94
