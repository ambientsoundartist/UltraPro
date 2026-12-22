#include "ZPlaneFilter.h"

namespace up94 {

namespace {
constexpr float kTwoPi = 6.2831853071795864769f;
constexpr float kMaxRadius = 0.994f;
constexpr float kDenormalGuard = 1.0e-20f;
} // namespace

void ZPlaneFilter::prepare(double sampleRate) noexcept {
    sr = std::max(8000.0, sampleRate);
    reset();
    lastFreq = -1.0f;
    updateCoeffsIfNeeded();
}

void ZPlaneFilter::reset() noexcept {
    for (auto& s : states) {
        s.z1 = 0.0f;
        s.z2 = 0.0f;
    }
}

void ZPlaneFilter::setCoordinates(float freqNorm, float morphNorm, float transform2Norm) noexcept {
    freq = std::clamp(freqNorm, 0.0f, 1.0f);
    morph = std::clamp(morphNorm, 0.0f, 1.0f);
    transform2 = std::clamp(transform2Norm, 0.0f, 1.0f);
}

BiquadPoleZero ZPlaneFilter::lerpSection(const BiquadPoleZero& a, const BiquadPoleZero& b, float t) noexcept {
    BiquadPoleZero out;
    // Log-space frequency interpolation preserves musical pitch intervals during morphing
    const float pfA = std::max(20.0f, a.poleFreqHz);
    const float pfB = std::max(20.0f, b.poleFreqHz);
    out.poleFreqHz = pfA * std::pow(pfB / pfA, t);

    const float zfA = std::max(20.0f, a.zeroFreqHz);
    const float zfB = std::max(20.0f, b.zeroFreqHz);
    out.zeroFreqHz = zfA * std::pow(zfB / zfA, t);

    out.poleRadius = std::clamp(a.poleRadius + (b.poleRadius - a.poleRadius) * t, 0.0f, kMaxRadius);
    out.zeroRadius = std::clamp(a.zeroRadius + (b.zeroRadius - a.zeroRadius) * t, 0.0f, kMaxRadius);
    out.b0 = a.b0 + (b.b0 - a.b0) * t;
    out.gain = a.gain + (b.gain - a.gain) * t;
    return out;
}

ZPlaneFilter::BiquadCoeffs ZPlaneFilter::poleZeroToCoeffs(const BiquadPoleZero& pz) const noexcept {
    const float nyquist = static_cast<float>(0.48 * sr);
    const float wPole = kTwoPi * std::clamp(pz.poleFreqHz, 20.0f, nyquist) / static_cast<float>(sr);
    const float wZero = kTwoPi * std::clamp(pz.zeroFreqHz, 20.0f, nyquist) / static_cast<float>(sr);

    const float rp = std::clamp(pz.poleRadius, 0.0f, kMaxRadius);
    const float rz = std::clamp(pz.zeroRadius, 0.0f, kMaxRadius);

    BiquadCoeffs c;
    c.b0 = pz.b0 * pz.gain;
    c.b1 = -2.0f * rz * std::cos(wZero) * c.b0;
    c.b2 = (rz * rz) * c.b0;
    c.a1 = -2.0f * rp * std::cos(wPole);
    c.a2 = rp * rp;
    return c;
}

void ZPlaneFilter::updateCoeffsIfNeeded() noexcept {
    if (currentCube == nullptr) return;
    if (currentCube == lastCube &&
        std::abs(freq - lastFreq) < 1.0e-5f &&
        std::abs(morph - lastMorph) < 1.0e-5f &&
        std::abs(transform2 - lastTransform2) < 1.0e-5f) {
        return;
    }

    lastCube = currentCube;
    lastFreq = freq;
    lastMorph = morph;
    lastTransform2 = transform2;

    const auto& c = currentCube->corners;
    // Trilinear interpolation indices: [transform2:4][morph:2][freq:1]
    for (int i = 0; i < kNumSections; ++i) {
        const auto f00 = lerpSection(c[0].sections[i], c[1].sections[i], freq);
        const auto f01 = lerpSection(c[2].sections[i], c[3].sections[i], freq);
        const auto f10 = lerpSection(c[4].sections[i], c[5].sections[i], freq);
        const auto f11 = lerpSection(c[6].sections[i], c[7].sections[i], freq);

        const auto m0 = lerpSection(f00, f01, morph);
        const auto m1 = lerpSection(f10, f11, morph);

        const auto finalPZ = lerpSection(m0, m1, transform2);
        coeffs[i] = poleZeroToCoeffs(finalPZ);
    }
}

float ZPlaneFilter::processSample(float input) noexcept {
    if (currentCube == nullptr) return input;
    updateCoeffsIfNeeded();

    float x = input * drive + kDenormalGuard;
    for (int i = 0; i < kNumSections; ++i) {
        const auto& c = coeffs[i];
        auto& s = states[i];

        // Transposed Direct Form II for numerical stability during coefficient morphing
        const float y = c.b0 * x + s.z1;
        s.z1 = c.b1 * x - c.a1 * y + s.z2;
        s.z2 = c.b2 * x - c.a2 * y;
        x = y;
    }

    // Soft tanh safety ceiling prevents explosive resonance peaks (a known UltraProteus/Morpheus trait)
    return std::tanh(x * currentCube->outputTrim);
}

} // namespace up94
