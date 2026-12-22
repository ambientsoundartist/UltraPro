# UltraProteus Z-Plane VST3 (JUCE 8 / C++20)

A clean-room VST3 instrument architecture inspired by the **1994 E-mu UltraProteus** (Morpheus engine), featuring:

- **32-voice polyphony** with dual-layer Primary/Secondary oscillator slots
- **14-pole Z-Plane 3D Filter Cube** (`7` cascaded biquad stages) with trilinear interpolation across **Frequency**, **Morph**, and **Transform 2**
- **ARMAdillo-style coefficient encoding** (polar / log-space stability-safe interpolation) with soft safety limiting against runaway resonant peaks
- **Dual 8-segment Function Generators** per voice, supporting per-segment Level, Time, Shape curves, Loops, and conditional **Jump** rules (e.g., `Jump to segment 4 if Velocity < 84`)
- **Note-On & Realtime Modulation Matrix** (PatchCord-style routing)
- **Built-in synth oscillators + user WAV sample loader** so you can load your own legally owned samples

## Important Note on "Exact" Hardware Emulation

This repository does **not** include copyrighted 1994 E-mu 16 MB sample ROMs, factory preset SysEx dumps, or proprietary H-chip coefficient tables. Instead, it gives you:
1. The complete DSP and modulation framework matching the UltraProteus signal flow.
2. Parametric starter Z-Plane filter cubes covering the iconic families (Standard LP/HP/BP/Notch, Flanger/Comb, Vocal Formants, Peaky/Resonant sweeps, Spectral/Phaser).
3. A documented JSON schema (`Docs/cube_schema.json`) to import your own measured or custom 2x2x2 filter cubes.

## Building (Windows / macOS / Linux)

Requirements:
- CMake >= 3.22
- C++20 compiler (MSVC 2022, Clang/Xcode, or GCC 12+)
- JUCE 8 (either fetched automatically by CMake or supplied via `JUCE_DIR`)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The compiled VST3 bundle will appear in `build/UltraProteusVST3_artefacts/Release/VST3/`.
