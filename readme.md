# UltraPro v1.0.0 — Clean-Room Z-Plane Filter Synthesizer (VST3)

**Crafted in collaboration by Audio Artisan × Gemini**

**UltraPro** is an open-source, clean-room **C++20 / JUCE 8** VST3 & Standalone software synthesizer inspired by the **1994 E-mu UltraProteus (Model 9053)** and its iconic Morpheus Z-Plane filter architecture. It pairs dual user-loadable true-stereo WAV sample layers with all **289 Z-Plane filter topologies (`F000–F288`)**, deep Note-On & Realtime modulation routing, dual 8-segment Function Generators, polyphonic portamento, crossfade/cross-switch, expression/footswitch control, and a dual digital FX A/B suite.

> **Clean-Room & Open-Source Notice:** UltraPro contains **zero** proprietary E-mu ROM samples, SysEx dumps, or H-chip coefficient tables. All DSP, filters, effects, envelopes, and UI assets are original clean-room implementations.

## Screenshots (v1.0.0 — All 10 Tabs)

&lt;table&gt;
  &lt;tr&gt;
    &lt;td align=&quot;center&quot; width=&quot;50%&quot;&gt;
      &lt;strong&gt;1. LAYERS&lt;/strong&gt; — Dual Z-Plane Filters &amp;amp; Envelopes&lt;br&gt;
      &lt;a href=&quot;screenshots/1-LAYERS.jpg&quot;&gt;&lt;img src=&quot;screenshots/1-LAYERS.jpg&quot; alt=&quot;LAYERS&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
    &lt;td align=&quot;center&quot; width=&quot;50%&quot;&gt;
      &lt;strong&gt;2. VOICE&lt;/strong&gt; — Polyphonic Portamento &amp;amp; Crossfade&lt;br&gt;
      &lt;a href=&quot;screenshots/2-VOICE.jpg&quot;&gt;&lt;img src=&quot;screenshots/2-VOICE.jpg&quot; alt=&quot;VOICE&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
  &lt;/tr&gt;
  &lt;tr&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;3. CTRL&lt;/strong&gt; — Pitch Bend, Pressure, MIDI A–D, Footswitches &amp;amp; Velocity Curves&lt;br&gt;
      &lt;a href=&quot;screenshots/3-CTRL.jpg&quot;&gt;&lt;img src=&quot;screenshots/3-CTRL.jpg&quot; alt=&quot;CTRL&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;4. LFOs&lt;/strong&gt; — Dual 5-Waveform LFO Engine&lt;br&gt;
      &lt;a href=&quot;screenshots/4-LFOS.jpg&quot;&gt;&lt;img src=&quot;screenshots/4-LFOS.jpg&quot; alt=&quot;LFOs&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
  &lt;/tr&gt;
  &lt;tr&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;5. FGs&lt;/strong&gt; — Dual 8-Segment Function Generators (63 Shapes)&lt;br&gt;
      &lt;a href=&quot;screenshots/5-FGS.PNG&quot;&gt;&lt;img src=&quot;screenshots/5-FGS.PNG&quot; alt=&quot;FGs&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;6. SAMPLES&lt;/strong&gt; — Tuning, Double+Detune &amp;amp; Embedded &lt;code&gt;smpl&lt;/code&gt; Loops&lt;br&gt;
      &lt;a href=&quot;screenshots/6-SAMPLES.jpg&quot;&gt;&lt;img src=&quot;screenshots/6-SAMPLES.jpg&quot; alt=&quot;SAMPLES&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
  &lt;/tr&gt;
  &lt;tr&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;7. MATRIX&lt;/strong&gt; — Full Note-On &amp;amp; Realtime Modulation Matrix&lt;br&gt;
      &lt;a href=&quot;screenshots/7-MATRIX.PNG&quot;&gt;&lt;img src=&quot;screenshots/7-MATRIX.PNG&quot; alt=&quot;MATRIX&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;8. FX&lt;/strong&gt; — Dual Digital FX A (24) &amp;amp; FX B (8) with B→A Routing&lt;br&gt;
      &lt;a href=&quot;screenshots/8-FX.PNG&quot;&gt;&lt;img src=&quot;screenshots/8-FX.PNG&quot; alt=&quot;FX&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
  &lt;/tr&gt;
  &lt;tr&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;9. SCOPES&lt;/strong&gt; — Auto-Gain Scope, Envelopes, FGs &amp;amp; 14-Pole Response&lt;br&gt;
      &lt;a href=&quot;screenshots/9-SCOPES.jpg&quot;&gt;&lt;img src=&quot;screenshots/9-SCOPES.jpg&quot; alt=&quot;SCOPES&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
    &lt;td align=&quot;center&quot;&gt;
      &lt;strong&gt;10. PRESETS&lt;/strong&gt; — &lt;code&gt;.up94&lt;/code&gt; Preset Library &amp;amp; WAV Bundling&lt;br&gt;
      &lt;a href=&quot;screenshots/10-PRESETS.PNG&quot;&gt;&lt;img src=&quot;screenshots/10-PRESETS.PNG&quot; alt=&quot;PRESETS&quot; width=&quot;460&quot;&gt;&lt;/a&gt;
    &lt;/td&gt;
  &lt;/tr&gt;
&lt;/table&gt;

---

## Key Features (v1.0.0)

### Pristine True-Stereo Audio Engine

* **Pure Dual WAV Sample Oscillators** — Load any mono or stereo WAV into Primary and Secondary layers (no built-in synth waveforms).

* **True Stereo Signal Path** — Both L and R channels are preserved independently through dual stereo `ToneLPFilter`, dual stereo `ZPlaneFilter`, and equal-power balance (bit-exact `L→L` / `R→R` at center pan, zero mono collapse).

* **4-Point Cubic Hermite (Catmull-Rom) Resampler** — Flat high-frequency passband across pitch shifts and sample-rate conversion (e.g., `44.1 kHz` samples played in a `48 kHz` host), plus a bit-exact unity fast path on integer sample frames.

* **Transparent Bypass Paths** — Clean bypass on `F000 Null Filter`, open `Tone` (`1.0`), and `FX Off` with soft-limiting engaged only when audio exceeds `0 dBFS`.

* **Embedded RIFF/RF64 `'smpl'` Loop Support** — Automatically reads embedded loop start/end points, root MIDI note, and loop mode (`FWD`, `PING-PONG`, `REV`, or `One-Shot`).

### 289 Z-Plane Filters (`F000–F288`)

* Complete clean-room catalog of all **289 filter types** in exact UltraProteus manual order across 2-frame, 4-frame square, 6-frame phantom cube, 8-frame cube, and 4-frame gain-reduced topologies.

* **14-Pole (7 cascaded biquads)** pole/zero interpolation with hardware-authentic rules:

  * **Note-On Latched (`*`)**: `Tone*`, `Freq*` (Transform 1), `Xform2*`, `Level*`, and `Filter Reverse`.

  * **Realtime Continuous**: `Morph` is the sole continuous Z-Plane filter modulation axis.

* **Per-Layer Sample Controls (`SAMPLES`)**: Start Offset\*, Transpose (`-24..+24 st`), Coarse Tune (`-36..+36 st`), Fine Tune (`-64..+64` in `1/64 st` steps), **Double + Detune** (`Off` / `01–15`, dual detuned oscillators with RMS compensation), **Nontranspose**, Loop, Reverse, and Pan.

### Voice, Portamento & Crossfade (`VOICE`)

* **Polyphonic Portamento** — Independent Primary/Secondary Rate (`Off`, `001–127`, scaling `5 ms` to `3.5 s`) and Shape (`Lin`, `Ex1–Ex8`) with live curve plots, plus Mode (`Mono (1 key)` through `Poly 5 keys`).

* **Crossfade & Cross-Switch** — `Off`, `X-Fade`, and `X-Switch` modes, Direction (`Pri -> Sec` / `Sec -> Pri`), Balance (`000–127`), Amount (`000–255`), and Cross-Switch Point (`000 (C-2)` to `127 (G8)`, default `064 (E3)`) with live slope/step visualization.

### Controllers & Expression (`CTRL`)

* **Pitch Bend Range** — `Global` (`±2 st`) or `±0` to `±12` semitones.

* **Pressure Amount** — `-128` to `+127` pre-mod-matrix scaler for both Mono (Channel Aftertouch) and Poly Pressure.

* **MIDI Controller Amounts (`A–D`)** — Four independent `-128` to `+127` pre-mod-matrix scalers for `CC1–CC4` (negative values invert controllers before reaching the Matrix).

* **Footswitch Control (`FS1 / CC64`, `FS2 / CC65`, `FS3 / CC66`)** — Route each footswitch to `Off`, `Sustain (Pri/Sec/Both)`, `Alt Vol Env (Pri/Sec/Both)`, `Alt Vol Rel (Pri/Sec/Both)`, `Cross-Switch`, or `Portamento (Pri/Sec/Both)` gate.

* **Velocity Curves** — `Off`, `Global`, and `Curve 1–4` matching the manual response curves with a live phosphor curve plot.

### Modulation, LFOs & Function Generators

* **Modulation Matrix (`MATRIX`)** — **10 Note-On** patch cords (`52` destinations) and **10 Realtime** patch cords (`37` destinations), amounts `-128..+127`.

  * *Note-On sources*: Key, Velocity, Pitch Wheel, Mod Wheel, Mono Press, MIDI A–D.

  * *Realtime sources*: LFO 1–2, FG 1–2, Aux Env, Pitch Wheel, Mod Wheel, Mono Press, Poly Press, MIDI A–D, Footswitch 1–3.

* **Dual 5-Waveform LFOs (`LFOs`)** — Triangle, Sine, Sawtooth, Square, and Random (S&H); Rate `0.052–25 Hz`, Delay `0–13 s`, Variation `0–127`, Amount `-128..+127`.

* **Dual 8-Segment Function Generators (`FGs`)** — `Abs`, `Delta`, and `Rand` segment types, Level `-127..+127`, Time `0..4095 ms`, **63 curve shapes**, **16 conditional jumps** (including manual-accurate `LFO1End`/`LFO2End` rounded checks), and `CVAL` thresholds.

* **Three Envelopes** — Independent Primary & Secondary **Alt Volume AHDSR** (`0–99`) plus shared **Aux DAHDSR** (Delay `0–127`, A/H/D/S/R `0–99`, signed Amount `-1..+1`).

### Dual Digital FX A/B (`FX`)

* **FX A (24 effects + Off)**: Chorus (`13–52 ms`), Flange (`0.026–13 ms`), Phaser, Delay (`209 ms`), Cross Delay (`209 ms`), Echo (`400 ms` w/ feedback LPF), Room, Warm Room, Small Room 1–2, Hall 1–3 (`100 ms` pre-delay on Hall 3), Chamber 1–2, Plate 1–2, Early Refl 1–4, Reverse Early Refl, Rain, Shimmer.

* **FX B (8 effects + Off)**: Fuzz (Input/Output LPF), Fuzz Lite, Chorus, Flange, Phaser, Delay (`104 ms`), Cross Delay (`104 ms`), Ring Mod (true `L × R` + carrier).

* **Routing**: `B -> A` send `0–100%`, with `101 = Only into FX A` series routing.

### Live Visual Scopes & Preset Management

* **Live Scopes (`SCOPES`)** — Auto-gain stereo oscilloscope (`1x–8x`), live Primary/Secondary/Aux envelope monitors with phosphor stage dots, animated 8-segment `FG 1` / `FG 2` traces showing exact curve shapes and jump arrows, and real-time dual 14-pole Z-Plane frequency response plot (`20 Hz – 18 kHz`).

* **Presets (`PRESETS`)** — `.up94` XML preset library with Save, Load, Delete, Refresh, Open Dir, and optional `COPY WAVS` bundling. Full DAW state recall (`getStateInformation` / `setStateInformation`).

## Building from Source

### Prerequisites

* CMake `>= 3.22`

* C++20 compiler (MSVC on Windows, GCC/Clang on Linux)

* Git (CMake automatically fetches **JUCE 8.0.4** via `FetchContent` if `JUCE_DIR` is not set)

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

```

Built outputs (VST3 & Standalone) are written under `build/UltraProteusVST3_artefacts/Release/`. Pre-built **Windows** and **Linux** artifacts are also generated automatically via GitHub Actions.

## Roadmap

* **Future Release (Sample & Preset Pack Edition)** — Curated royalty-free WAV sample pack and factory `.up94` preset bank bundled for instant out-of-the-box playing.

## Credits

* **Design, Hardware Verification, Testing & Preset Engineering:** Audio Artisan

* **Architecture, Clean-Room DSP & JUCE 8 Engineering:** Gemini

* *Based conceptually on the 1994 E-mu UltraProteus Operation Manual (FI434 Rev. A).*