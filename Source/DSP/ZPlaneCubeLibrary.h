#pragma once

#include "ZPlaneFilter.h"
#include <vector>
#include <cmath>

namespace up94 {

// Clean-room procedural starter bank (U01-U12) inspired by the filter families
// and documented topologies in the 1994 E-mu UltraProteus Operation Manual (FI434 Rev. A).
// Does NOT contain proprietary E-mu H-chip coefficient tables.
// Users can extend this bank or load measured cubes via JSON.
class ZPlaneCubeLibrary {
public:
    ZPlaneCubeLibrary() { buildStarterBank(); }

    const std::vector<ZPlaneCube>& getCubes() const noexcept { return cubes; }
    const ZPlaneCube* getCube(int index) const noexcept {
        if (cubes.empty()) return nullptr;
        return &cubes[std::clamp(index, 0, static_cast<int>(cubes.size()) - 1)];
    }

private:
    static BiquadPoleZero makeResonantPole(float freqHz, float radius,
                                           float zeroFreqHz = 20000.0f, float zeroRadius = 0.0f,
                                           float b0 = 1.0f, float gainScale = 1.0f) {
        BiquadPoleZero pz;
        pz.poleFreqHz = freqHz;
        pz.poleRadius = radius;
        pz.zeroFreqHz = zeroFreqHz;
        pz.zeroRadius = zeroRadius;
        pz.b0 = b0;
        // Exact DC (z=1) unity gain normalization for pole/zero biquad:
        // |1 - 2*rp*cos(wP) + rp^2| / |1 - 2*rz*cos(wZ) + rz^2|
        const float wP = 6.2831853f * std::clamp(freqHz, 20.0f, 19000.0f) / 44100.0f;
        const float wZ = 6.2831853f * std::clamp(zeroFreqHz, 20.0f, 19000.0f) / 44100.0f;
        const float denDC = std::max(0.0001f, 1.0f - 2.0f * radius * std::cos(wP) + radius * radius);
        const float numDC = std::max(0.0001f, 1.0f - 2.0f * zeroRadius * std::cos(wZ) + zeroRadius * zeroRadius);
        pz.gain = std::clamp((denDC / numDC) * gainScale, 0.001f, 4.0f);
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

        // U01: Classic Morphing Lowpass Cube (Standard F044-F069 family)
        {
            ZPlaneCube cube;
            cube.name = "U01 BrickWalLP";
            cube.category = "Standard";
            cube.manualFamily = "F044-F069";
            cube.topology = CubeTopology::EightFrameCube;
            cube.outputTrim = 0.55f;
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

        // U02: Vocal Formant Cube using exact paravowel peaks from manual p. 182 (A/E/O/U)
        {
            ZPlaneCube cube;
            cube.name = "U02 Vocal AEOU";
            cube.category = "Vocal";
            cube.manualFamily = "F230-F234";
            cube.topology = CubeTopology::EightFrameCube;
            cube.outputTrim = 0.65f;
            const float paravowels[4][5] = {
                { 800.0f, 1150.0f, 2800.0f, 3500.0f, 4950.0f }, // A (manual p. 182)
                { 400.0f, 1600.0f, 2700.0f, 3300.0f, 4900.0f }, // E (manual p. 182)
                { 450.0f,  800.0f, 2830.0f, 3500.0f, 4950.0f }, // O (manual p. 182)
                { 325.0f,  700.0f, 2530.0f, 3500.0f, 4950.0f }, // U (manual p. 182)
            };
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const int v = (t << 1) | m;
                        const float shift = (f == 0) ? 0.80f : 1.35f;
                        const float r = (t == 0) ? 0.96f : 0.978f;
                        for (int s = 0; s < 7; ++s) {
                            if (s < 5) {
                                const float pf = paravowels[v][s] * shift;
                                const float zf = (s < 4)
                                    ? std::sqrt(paravowels[v][s] * paravowels[v][s + 1]) * shift
                                    : pf * 1.38f;
                                const float zr = (s < 4) ? 0.93f : 0.78f;
                                cube.corners[idx].sections[s] = makeResonantPole(pf, r, zf, zr, 1.0f, 0.92f);
                            } else {
                                cube.corners[idx].sections[s] = makeBypass();
                            }
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // U03: Flanger / Comb Cube (Flangers F001-F020 family)
        {
            ZPlaneCube cube;
            cube.name = "U03 CubeFlanger";
            cube.category = "Flanging";
            cube.manualFamily = "F001-F020";
            cube.topology = CubeTopology::EightFrameCube;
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

        // U04: Peaky Harmonic Resonator Cube (Complex F076-F194 family)
        {
            ZPlaneCube cube;
            cube.name = "U04 Rev Peaks";
            cube.category = "Complex";
            cube.manualFamily = "F076-F194";
            cube.topology = CubeTopology::EightFrameCube;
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

        // U05: Band-Pass / Notch Swept Cube (Standard F044-F069 family)
        {
            ZPlaneCube cube;
            cube.name = "U05 PZ Notch";
            cube.category = "Standard";
            cube.manualFamily = "F044-F069";
            cube.topology = CubeTopology::EightFrameCube;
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

        // U06: Diphthong 4-Frame Square (F021-F043 family, FourFrameSquare topology)
        {
            ZPlaneCube cube;
            cube.name = "U06 Dipthng.4";
            cube.category = "Dipthongs";
            cube.manualFamily = "F021-F043";
            cube.topology = CubeTopology::FourFrameSquare;
            cube.outputTrim = 0.68f;
            const float vU[5] = { 325.0f,  700.0f, 2530.0f, 3500.0f, 4950.0f };
            const float vA[5] = { 800.0f, 1150.0f, 2800.0f, 3500.0f, 4950.0f };
            const float vO[5] = { 450.0f,  800.0f, 2830.0f, 3500.0f, 4950.0f };
            const float vE[5] = { 400.0f, 1600.0f, 2700.0f, 3300.0f, 4900.0f };
            const float* grid[4] = { vU, vA, vO, vE };
            for (int cIdx = 0; cIdx < 4; ++cIdx) {
                for (int s = 0; s < 7; ++s) {
                    if (s < 5) {
                        const float pf = grid[cIdx][s];
                        const float zf = (s < 4)
                            ? std::sqrt(grid[cIdx][s] * grid[cIdx][s + 1])
                            : pf * 1.35f;
                        cube.corners[cIdx].sections[s] = makeResonantPole(pf, (cIdx >= 2) ? 0.93f : 0.89f, zf, 0.84f, 1.0f, 0.92f);
                    } else {
                        cube.corners[cIdx].sections[s] = makeBypass();
                    }
                }
            }
            cubes.push_back(cube);
        }

        // U07: EQ Tilt 2-Frame Linear (EQ F070-F075 family, TwoFrame topology)
        {
            ZPlaneCube cube;
            cube.name = "U07 EQ Tilt 2F";
            cube.category = "EQ";
            cube.manualFamily = "F070-F075";
            cube.topology = CubeTopology::TwoFrame;
            cube.outputTrim = 0.88f;
            for (int f = 0; f < 2; ++f) {
                const float loFreq = (f == 0) ? 180.0f : 320.0f;
                const float hiFreq = (f == 0) ? 1800.0f : 5200.0f;
                const float loR = (f == 0) ? 0.82f : 0.45f;
                const float hiR = (f == 0) ? 0.45f : 0.84f;
                cube.corners[f].sections[0] = makeResonantPole(loFreq, loR, 120.0f, 0.25f, 1.0f);
                cube.corners[f].sections[1] = makeResonantPole(950.0f, 0.50f, 950.0f, 0.35f, 1.0f);
                cube.corners[f].sections[2] = makeResonantPole(hiFreq, hiR, hiFreq * 0.7f, 0.20f, 1.0f);
                for (int s = 3; s < 7; ++s) cube.corners[f].sections[s] = makeBypass();
            }
            cubes.push_back(cube);
        }

        // U08: Vari-Pole Order Morph (Vari-Pole F198-F204 family)
        {
            ZPlaneCube cube;
            cube.name = "U08 Vari-Pole";
            cube.category = "Vari-Pole";
            cube.manualFamily = "F198-F204";
            cube.topology = CubeTopology::EightFrameCube;
            cube.outputTrim = 0.78f;
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float fc = (f == 0) ? 200.0f : 5400.0f;
                        const int activePoles = (m == 0) ? 2 : 7;
                        const float r = (t == 0) ? 0.78f : 0.91f;
                        for (int s = 0; s < 7; ++s) {
                            cube.corners[idx].sections[s] = (s < activePoles)
                                ? makeResonantPole(fc * (1.0f + s * 0.06f), r)
                                : makeBypass();
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // U09: Tracking Bandpass 4-Frame Gain Reduced (Tracking F205-F210 family)
        {
            ZPlaneCube cube;
            cube.name = "U09 TrackBPF.4";
            cube.category = "Tracking";
            cube.manualFamily = "F205-F210";
            cube.topology = CubeTopology::FourFrameGainReduced;
            cube.outputTrim = 0.85f;
            for (int m = 0; m < 2; ++m) {
                for (int f = 0; f < 2; ++f) {
                    const int idx = (m << 1) | f;
                    const float fc = (f == 0) ? 240.0f : 3800.0f;
                    const float r = (m == 0) ? 0.84f : 0.96f;
                    for (int s = 0; s < 7; ++s) {
                        cube.corners[idx].sections[s] = (s < 3)
                            ? makeResonantPole(fc * (1.0f + s * 0.14f), r, fc * 0.4f, 0.55f, 1.0f)
                            : makeBypass();
                    }
                }
            }
            cubes.push_back(cube);
        }

        // U10: Parametric Tracking 6-Frame Phantom Cube (F211-F218 family)
        {
            ZPlaneCube cube;
            cube.name = "U10 ParaTrack6";
            cube.category = "ParaTrack";
            cube.manualFamily = "F211-F218";
            cube.topology = CubeTopology::SixFramePhantom;
            cube.outputTrim = 0.72f;
            for (int cIdx = 0; cIdx < 6; ++cIdx) {
                const bool hiFreq = (cIdx & 1) != 0;
                const bool hiMorph = (cIdx == 2 || cIdx == 3);
                const bool isPhantom = (cIdx >= 4);
                const float f1 = hiFreq ? 1600.0f : 320.0f;
                const float f2 = isPhantom ? f1 * 2.8f : (hiMorph ? f1 * 2.2f : f1 * 1.45f);
                const float r = isPhantom ? 0.95f : (hiMorph ? 0.90f : 0.76f);
                cube.corners[cIdx].sections[0] = makeResonantPole(f1, r, f1 * 0.88f, 0.50f, 1.0f);
                cube.corners[cIdx].sections[1] = makeResonantPole(f2, r * 0.98f, f2 * 1.15f, 0.55f, 1.0f);
                cube.corners[cIdx].sections[2] = makeResonantPole(f2 * 1.35f, 0.70f, f2 * 1.6f, 0.45f, 1.0f);
                for (int s = 3; s < 7; ++s) cube.corners[cIdx].sections[s] = makeBypass();
            }
            cubes.push_back(cube);
        }

        // U11: Harmonic Shifter Cube (F219-F229 family)
        {
            ZPlaneCube cube;
            cube.name = "U11 HarmShift";
            cube.category = "Harmonic";
            cube.manualFamily = "F219-F229";
            cube.topology = CubeTopology::EightFrameCube;
            cube.outputTrim = 0.62f;
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float fund = (f == 0) ? 165.0f : 440.0f;
                        const float harmonicRatio = (m == 0) ? 1.0f : (t == 0 ? 1.5f : 2.0f);
                        const float r = (t == 0) ? 0.89f : 0.95f;
                        for (int s = 0; s < 7; ++s) {
                            const float pf = fund * static_cast<float>(s + 1) * harmonicRatio;
                            cube.corners[idx].sections[s] = makeResonantPole(pf, r, pf * 0.78f, 0.40f, 1.0f);
                        }
                    }
                }
            }
            cubes.push_back(cube);
        }

        // U12: Brass / Woodwind Instrument Formant Body (F235-F267 family)
        {
            ZPlaneCube cube;
            cube.name = "U12 BrassForm";
            cube.category = "Instrument";
            cube.manualFamily = "F235-F267";
            cube.topology = CubeTopology::EightFrameCube;
            cube.outputTrim = 0.68f;
            const float brassBody[4] = { 420.0f, 980.0f, 2150.0f, 3600.0f };
            const float woodBody[4]  = { 310.0f, 1250.0f, 2600.0f, 4400.0f };
            for (int t = 0; t < 2; ++t) {
                for (int m = 0; m < 2; ++m) {
                    for (int f = 0; f < 2; ++f) {
                        const int idx = (t << 2) | (m << 1) | f;
                        const float shift = (f == 0) ? 0.82f : 1.38f;
                        const float blend = (m == 0) ? 0.0f : 1.0f;
                        const float r = (t == 0) ? 0.88f : 0.935f;
                        for (int s = 0; s < 7; ++s) {
                            if (s < 4) {
                                const float hz = (brassBody[s] * (1.0f - blend) + woodBody[s] * blend) * shift;
                                const float hzN = (s < 3) ? (brassBody[s + 1] * (1.0f - blend) + woodBody[s + 1] * blend) * shift : hz * 1.45f;
                                cube.corners[idx].sections[s] = makeResonantPole(hz, r, std::sqrt(hz * hzN), 0.78f, 1.0f, 0.95f);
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
