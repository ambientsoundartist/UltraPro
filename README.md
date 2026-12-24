# UltraProteus Z-Plane VST3 (JUCE 8 / C++20)

A clean-room, open-source VST3 instrument inspired by the **1994 E-mu UltraProteus** (Model 9053, Morpheus engine), featuring a custom hardware-style resizable GUI with live phosphor scopes and dual user-loadable WAV oscillators.

## Highlights (v0.8.0)

- **32-voice polyphony** with pure dual-layer **Primary / Secondary user WAV sample** slots (no built-in synth waveforms)
- **Independent 14-Pole Z-Plane Filter Cubes** (`7` cascaded biquads) per layer across all 5 documented topologies (2-frame, 4-frame square, 6-frame phantom, 8-frame cube, 4-frame gain-reduced), with **Filter Reverse** and strict Note-On vs. Realtime **Morph** separation
- **12 Starter Cubes (`U01–U12`)** including DC-normalized passbands and paired anti-formant zeros for vocal vowel peaks & notches (`U02 Vocal AEOU`)
- **Dual 8-Segment Function Generators** (`63` shapes, `Abs`/`Δ`/`r`/`rΔ` level types, `0–4095 ms`, `16` conditional jump rules, CC `64–66` footswitch support)
- **10 Note-On + 10 Realtime PatchCord Matrix** with signed `-128..+127` scaling, MIDI `A–D` (`CC 1–4`), Aftertouch, and **`LFO 1 / 2 Amt`** for classic Mod Wheel vibrato depth
- **5-Waveform LFO Engine** (`Rand S&H`, `Tri`, `Sine`, `Saw`, `Square`) with `Delay (0–13 s)`, `Variation`, and `Amount (-128..+127)`
- **Per-Layer Sample Controls** (`Start*`, `Loop / One-Shot`, `Reverse`, `Transpose -24..+24 st`, equal-power stereo `Pan`)
- **Stereo Dual Digital FX (A/B)**: Chorus, Flange, Phaser, Delay, Echo, Room/Hall/Plate Reverb, Fuzz, Fuzz Lite, and Ring Modulator with `B → A` routing (`0–100%`, `101 = Only`)
- **Live Animated Scopes**: 30 FPS phosphor oscilloscope, live envelope & FG meters, and exact dual 14-pole frequency response (`20 Hz – 18 kHz`)
- **Preset Library (`.up94`)**: Save, load, browse, and delete presets with optional **Copy WAVs to Library** so patches stay self-contained
- **Hardware-Style Resizable GUI**: Brushed black anodized faceplate, backlit lime-green 16×2 LCD, proportional drag-to-resize (`70%–200%`)

## Screenshots

### Dual Layers & Aux DAHDSR
<img src="screenshots/ss1.PNG" alt="Dual Layers & Aux DAHDSR" width="100%" />

### 10+10 PatchCord Matrix (Note-On & Realtime)
<img src="screenshots/ss2.PNG" alt="10+10 PatchCord Matrix" width="100%" />

### 8-Segment, 63-Shape Function Generators
<img src="screenshots/ss3.PNG" alt="8-Segment, 63-Shape Function Generators" width="100%" />

### Live Oscilloscope, Envelopes & Dual 14-Pole Z-Plane Filter Display
<img src="screenshots/ss4.PNG" alt="Live Oscilloscope, Envelopes & Dual 14-Pole Z-Plane Filter Display" width="100%" />

### Stereo Dual Digital FX (A/B) with B → A Routing
<img src="screenshots/ss5.PNG" alt="Stereo Dual Digital FX (A/B)" width="100%" />

### Preset Library (`.up94`) & Self-Contained WAV Manager
<img src="screenshots/ss6.PNG" alt="Preset Library & WAV Manager" width="100%" />

### Per-Layer Sample Controls (`Start*`, `Transpose`, `Pan`, `Loop`, `Reverse`)
<img src="screenshots/ss7.PNG" alt="Per-Layer Sample Controls" width="100%" />

### 5-Waveform LFO Engine
<img src="screenshots/ss8.PNG" alt="5-Waveform LFO Engine" width="100%" />

## Important Note on "Exact" Hardware Emulation

This repository is a clean-room implementation written from documented architecture and synthesis principles. It does **not** include copyrighted 1994 E-mu sample ROMs, factory preset SysEx dumps, or proprietary H-chip coefficient tables.
