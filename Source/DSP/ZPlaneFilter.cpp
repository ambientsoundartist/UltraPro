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
    lastMorph = -1.0f;
    lastTransform2 = -1.0f;
    lastCube = nullptr;
    updateCoeffsIfNeeded();
}

void ZPlaneFilter::reset() noexcept {
    for (auto& s : states) {
        s.z1 = 0.0f;
        s.z2 = 0.0f;
    }
}

void ZPlaneFilter::setNoteOnParameters(float freqTrackingNorm,
                                       float transform2Norm,
                                       float filterLevelNorm,
                                       bool reverse) noexcept {
    freq = std::clamp(freqTrackingNorm, 0.0f, 1.0f);
    transform2 = std::clamp(transform2Norm, 0.0f, 1.0f);
    filterLevel = std::clamp(filterLevelNorm, 0.0f, 1.5f);
    filterReverse = reverse;
}

void ZPlaneFilter::setMorphRealtime(float morphNorm) noexcept {
    morph = std::clamp(morphNorm, 0.0f, 1.0f);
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

BiquadPoleZero ZPlaneFilter::evalSection(const ZPlaneCube& cube, int i,
                                         float fEff, float mEff, float t2Eff) noexcept {
    const auto& c = cube.corners;
    switch (cube.topology) {
        case CubeTopology::TwoFrame:
            return lerpSection(c[0].sections[i], c[1].sections[i], fEff);
        case CubeTopology::FourFrameSquare:
        case CubeTopology::FourFrameGainReduced: {
            const auto f0 = lerpSection(c[0].sections[i], c[1].sections[i], fEff);
            const auto f1 = lerpSection(c[2].sections[i], c[3].sections[i], fEff);
            return lerpSection(f0, f1, mEff);
        }
        case CubeTopology::SixFramePhantom: {
            const auto f00 = lerpSection(c[0].sections[i], c[1].sections[i], fEff);
            const auto f01 = lerpSection(c[2].sections[i], c[3].sections[i], fEff);
            const auto baseSq = lerpSection(f00, f01, mEff);
            const auto phantom = lerpSection(c[4].sections[i], c[5].sections[i], fEff);
            return lerpSection(baseSq, phantom, t2Eff);
        }
        case CubeTopology::EightFrameCube:
        default: {
            const auto f00 = lerpSection(c[0].sections[i], c[1].sections[i], fEff);
            const auto f01 = lerpSection(c[2].sections[i], c[3].sections[i], fEff);
            const auto f10 = lerpSection(c[4].sections[i], c[5].sections[i], fEff);
            const auto f11 = lerpSection(c[6].sections[i], c[7].sections[i], fEff);
            const auto m0 = lerpSection(f00, f01, mEff);
            const auto m1 = lerpSection(f10, f11, mEff);
            return lerpSection(m0, m1, t2Eff);
        }
    }
}

ZPlaneFilter::BiquadCoeffs ZPlaneFilter::poleZeroToCoeffsStatic(const BiquadPoleZero& pz, double sampleRate) noexcept {
    const float srSafe = static_cast<float>(std::max(8000.0, sampleRate));
    const float nyquist = 0.48f * srSafe;
    const float wPole = kTwoPi * std::clamp(pz.poleFreqHz, 20.0f, nyquist) / srSafe;
    const float wZero = kTwoPi * std::clamp(pz.zeroFreqHz, 20.0f, nyquist) / srSafe;

    const float rp = std::clamp(pz.poleRadius, 0.0f, kMaxRadius);
    const float rz = std::clamp(pz.zeroRadius, 0.0f, kMaxRadius);

    // Normalize interpolated section directly at DC (z=1) to prevent gain blow-up
    // when log-interpolating pole/zero frequencies across wide cube corners.
    float effGain = pz.gain;
    if (rp > 0.01f || rz > 0.01f) {
        const float denDC = std::max(0.0001f, 1.0f - 2.0f * rp * std::cos(wPole) + rp * rp);
        const float numDC = std::max(0.0001f, 1.0f - 2.0f * rz * std::cos(wZero) + rz * rz);
        effGain = std::clamp(denDC / numDC, 0.0001f, 4.0f);
    }

    BiquadCoeffs c;
    c.b0 = pz.b0 * effGain;
    c.b1 = -2.0f * rz * std::cos(wZero) * c.b0;
    c.b2 = (rz * rz) * c.b0;
    c.a1 = -2.0f * rp * std::cos(wPole);
    c.a2 = rp * rp;
    return c;
}

ZPlaneFilter::BiquadCoeffs ZPlaneFilter::poleZeroToCoeffs(const BiquadPoleZero& pz) const noexcept {
    return poleZeroToCoeffsStatic(pz, sr);
}

void ZPlaneFilter::updateCoeffsIfNeeded() noexcept {
    if (currentCube == nullptr) return;
    if (currentCube == lastCube &&
        filterReverse == lastReverse &&
        std::abs(freq - lastFreq) < 1.0e-5f &&
        std::abs(morph - lastMorph) < 1.0e-5f &&
        std::abs(transform2 - lastTransform2) < 1.0e-5f) {
        return;
    }

    lastCube = currentCube;
    lastReverse = filterReverse;
    lastFreq = freq;
    lastMorph = morph;
    lastTransform2 = transform2;

    const float fEff  = filterReverse ? (1.0f - freq) : freq;
    const float mEff  = filterReverse ? (1.0f - morph) : morph;
    const float t2Eff = filterReverse ? (1.0f - transform2) : transform2;

    bool allUnity = (currentCube->distortionDrive <= 0.0f);
    for (int i = 0; i < kNumSections; ++i) {
        coeffs[i] = poleZeroToCoeffs(evalSection(*currentCube, i, fEff, mEff, t2Eff));
        const auto& c = coeffs[i];
        if (std::abs(c.b0 - 1.0f) > 1.0e-5f || std::abs(c.b1) > 1.0e-5f ||
            std::abs(c.b2) > 1.0e-5f || std::abs(c.a1) > 1.0e-5f || std::abs(c.a2) > 1.0e-5f) {
            allUnity = false;
        }
    }
    unityBypass = allUnity;
}

float ZPlaneFilter::processSample(float input) noexcept {
    if (currentCube == nullptr) return input;
    updateCoeffsIfNeeded();

    if (unityBypass && std::abs(drive - 1.0f) < 1.0e-4f) {
        const float out = input * currentCube->outputTrim * filterLevel;
        return (std::abs(out) > 1.0f) ? std::tanh(out) : out;
    }

    const float topoTrim = (currentCube->topology == CubeTopology::FourFrameGainReduced) ? 0.68f : 1.0f;
    float x = input * drive + kDenormalGuard;
    for (int i = 0; i < kNumSections; ++i) {
        const auto& c = coeffs[i];
        auto& s = states[i];

        const float y = c.b0 * x + s.z1;
        s.z1 = c.b1 * x - c.a1 * y + s.z2;
        s.z2 = c.b2 * x - c.a2 * y;
        x = y;
    }

    float out = x * currentCube->outputTrim * topoTrim * filterLevel;
    if (currentCube->distortionDrive > 0.0f)
        out = std::tanh(out * currentCube->distortionDrive) * 0.92f;
    return (std::abs(out) > 1.0f) ? std::tanh(out) : out;
}

float ZPlaneFilter::computeMagnitudeDB(const ZPlaneCube* cube,
                                       float freqNorm,
                                       float morphNorm,
                                       float transform2Norm,
                                       bool reverse,
                                       float testFreqHz,
                                       double sampleRate,
                                       float filterLevelNorm) noexcept {
    if (cube == nullptr) return 0.0f;
    const float fC  = std::clamp(freqNorm, 0.0f, 1.0f);
    const float mC  = std::clamp(morphNorm, 0.0f, 1.0f);
    const float t2C = std::clamp(transform2Norm, 0.0f, 1.0f);
    const float fEff  = reverse ? (1.0f - fC) : fC;
    const float mEff  = reverse ? (1.0f - mC) : mC;
    const float t2Eff = reverse ? (1.0f - t2C) : t2C;

    const double srSafe = std::max(8000.0, sampleRate);
    const double w = static_cast<double>(kTwoPi) * static_cast<double>(std::clamp(testFreqHz, 20.0f, static_cast<float>(0.48 * srSafe))) / srSafe;
    const double cosW  = std::cos(w);
    const double sinW  = std::sin(w);
    const double cos2W = std::cos(2.0 * w);
    const double sin2W = std::sin(2.0 * w);

    double totalMagSq = 1.0;
    for (int i = 0; i < kNumSections; ++i) {
        const auto c = poleZeroToCoeffsStatic(evalSection(*cube, i, fEff, mEff, t2Eff), srSafe);
        const double numRe = c.b0 + c.b1 * cosW + c.b2 * cos2W;
        const double numIm = -c.b1 * sinW - c.b2 * sin2W;
        const double denRe = 1.0 + c.a1 * cosW + c.a2 * cos2W;
        const double denIm = -c.a1 * sinW - c.a2 * sin2W;
        const double numSq = numRe * numRe + numIm * numIm;
        const double denSq = std::max(1.0e-12, denRe * denRe + denIm * denIm);
        totalMagSq *= (numSq / denSq);
    }

    const float topoTrim = (cube->topology == CubeTopology::FourFrameGainReduced) ? 0.68f : 1.0f;
    const double outScale = static_cast<double>(cube->outputTrim * topoTrim * std::clamp(filterLevelNorm, 0.0f, 1.5f));
    const double mag = std::sqrt(std::max(1.0e-12, totalMagSq)) * std::max(1.0e-6, outScale);
    return std::clamp(static_cast<float>(20.0 * std::log10(mag)), -48.0f, 36.0f);
}

} // namespace up94
