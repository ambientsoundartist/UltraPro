#pragma once

#include "ZPlaneFilter.h"
#include <vector>
#include <cmath>

namespace up94 {

// Procedural starter bank representing the iconic E-mu UltraProteus/Morpheus
// filter families (Standard, Vocal, Flanger/Comb, Peaky, Phaser/Spectral).
// Users can extend this bank or load measured 2x2x2 cubes via JSON.
class ZPlaneCubeLibrary {
public:
    ZPlaneCubeLibrary() { buildStarterBank(); }

    const std::vector<ZPlaneCube>& getCubes() const noexcept { return cubes; }
    const ZPlaneCube* getCube(int index) const noexcept {
        if (cubes.empty()) return nullptr;
        return &cubes[std::clamp(index, 0, static_cast<int>(cubes.size()) - 1)];
    }

private:
    static BiquadPoleZero makeResonantPole(float freqHz, float radius, float zeroFreqHz = 20000.0f, float zeroRadius = 0.0f, float b0 = 1.0f) {
        BiquadPoleZero pz;
        pz.poleFreqHz = freqHz;
        pz.poleRadius = radius;
        pz.zeroFreqHz = zeroFreqHz;
        pz.zeroRadius = zeroRadius;
        pz.b0 = b0;
        pz.gain = (1.0f - radius) * 1.1f;
        return pz;
    }

    static BiquadPoleZero makeBypass() {
        BiquadPoleZero pz;
        pz.poleRadius = 0.0f;
        pz.zeroRadius = 0.0f;
        pz.b0 = 1.0f;
        pz.gain = 1.0f;
        return pz;
    }

    void buildStarterBank() {
        cubes.clear();

        // 1. Classic 4-Pole/14-Pole Morphing Lowpass Cube
        {
            ZPlaneCube cube;
            cube.name = "U01 BrickWalLP";
            cube.category = "Standard";
            cube.outputTrim = 0.85f;
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float baseF = (f == 0) ? 140.0f : 6500.0f;
                        const float r = (m == 0) ? 0.55f : (t == 0 ? 0.88f : 0.94f);
                        for (int s = 0; s < 7; ++s) {
                            cube.corners[idx].sections[s] = (s < 4)
                                ? makeResonantPole(baseF * (1.0f + s * 0.04f), r)
                                : makeBypass();
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // 2. Vocal Formant Cube (A -> E -> I -> O -> U style formant morphing)
        {
            ZPlaneCube cube;
            cube.name = "U02 Vocal Cube";
            cube.category = "Vocal";
            cube.outputTrim = 0.65f;
            const float formants[4][3] = {
                {730.0f, 1090.0f, 2440.0f}, // /a/
                {530.0f, 1840.0f, 2480.0f}, // /e/
                {270.0f, 2290.0f, 3010.0f}, // /i/
                {570.0f,  840.0f, 2410.0f}, // /o/
            };
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const int v = (t << 1) | m;
                        const float shift = (f == 0) ? 0.75f : 1.55f;
                        const float r = (t == 0) ? 0.91f : 0.95f;
                        for (int s = 0; s < 7; ++s) {
                            if (s < 3) {
                                cube.corners[idx].sections[s] = makeResonantPole(formants[v][s] * shift, r);
                            } else {
                                cube.corners[idx].sections[s] = makeBypass();
                            }
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // 3. Flanger / Comb Cube
        {
            ZPlaneCube cube;
            cube.name = "U03 CubeFlanger";
            cube.category = "Flanging";
            cube.outputTrim = 0.75f;
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float base = (f == 0) ? 220.0f : 1400.0f;
                        const float spread = (m == 0) ? 1.5f : 2.1f;
                        const float rz = (t == 0) ? 0.92f : 0.97f;
                        for (int s = 0; s < 7; ++s) {
                            const float nf = base * std::pow(spread, static_cast<float>(s) * 0.55f);
                            cube.corners[idx].sections[s] = makeResonantPole(nf, 0.72f, nf * 1.12f, rz, 1.0f);
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // 4. Peaky Harmonic Resonator Cube
        {
            ZPlaneCube cube;
            cube.name = "U04 Rev Peaks";
            cube.category = "Peaky";
            cube.outputTrim = 0.55f;
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float root = (f == 0) ? 180.0f : 900.0f;
                        const float mult = (t == 0) ? 1.414f : 1.732f;
                        const float r = (m == 0) ? 0.86f : 0.965f;
                        for (int s = 0; s < 7; ++s) {
                            const float pf = root * (1.0f + s * mult * 0.65f);
                            cube.corners[idx].sections[s] = makeResonantPole(pf, r, pf * 0.85f, 0.65f, 1.0f);
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // 5. Band-Pass / Notch Swept Cube
        {
            ZPlaneCube cube;
            cube.name = "U05 PZ Notch";
            cube.category = "Standard";
            cube.outputTrim = 0.80f;
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float fc = (f == 0) ? 260.0f : 4200.0f;
                        const float notchMul = (m == 0) ? 1.0f : 1.8f;
                        const float zr = (t == 0) ? 0.95f : 0.99f;
                        for (int s = 0; s < 7; ++s) {
                            if (s < 3) {
                                cube.corners[idx].sections[s] = makeResonantPole(fc * (1.0f + s * 0.25f), 0.82f, fc * notchMul * (1.0f + s * 0.15f), zr, 1.0f);
                            } else {
                                cube.corners[idx].sections[s] = makeBypass();
                            }
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }
    }

    std::vector<ZPlaneCube> cubes;
};

} // namespace up94
