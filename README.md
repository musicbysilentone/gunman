# GUNMAN

**Tearout dubstep gun-bass synth (VST3, Windows + macOS).** Load any sound, GUNMAN tears it into a gun:
four layers (Transient, Noise, Body, Sub), a sample-FX stage (The Torture) and an 11-slot effect chain
(The Ritual). Every MIDI note re-renders the whole gun in the background, re-tuned to the note
(everything except Transient and Noise follows the pitch). Export the result as a 24-bit WAV or drag it straight into your DAW.

## Updates

GUNMAN checks this repository's latest GitHub Release when its window opens (once per DAW session). If a newer version exists, an **UPDATE** button appears in the header; it downloads the zip for your OS into Downloads – close the DAW and run the installer inside.

## Download

Builds are made by GitHub Actions on every push to `main`:
**Actions → Build GUNMAN → latest run → Artifacts**

- `GUNMAN-Windows-x64.zip` – VST3 + factory library + installer (`Install-GUNMAN.bat`)
- `GUNMAN-macOS-Universal.zip` – VST3 (Apple Silicon + Intel) + library + installer (`install_mac.command`)

Push a tag such as `v1.0.0` to publish the same zips as a GitHub Release.

## Repository layout

| Path | What |
|---|---|
| `Source/DSP.h` | Offline DSP primitives: biquads, distortion curves, FFT convolution, OTT, envelopes |
| `Source/GunEngine.h` | The gun renderer (one note → one stereo buffer) |
| `Source/Params.h` | Parameter table – single source of truth for automation, GUI and docs |
| `Source/Library.h` | Sample library scanning/loading |
| `Source/PluginProcessor.*` | VST3 processor: background renderer, per-note cache, MIDI voices, state |
| `Source/PluginEditor.*` | GUI (scaled, resizable) |
| `tools/RenderTest.cpp` | Headless test – renders guns to WAV (runs in CI) |
| `tools/HostTest.cpp`, `tools/UITest.cpp` | Dev tools: load the VST3 like a host, snapshot the GUI |
| `Library/` | Factory sample library (see `Library/CREDITS.md`) |
| `scripts/` | Installers and install notes packed into the release zips |
| `docs/GUNMAN_Dokumentace.md` | Full user manual + technical spec (Czech) |

## Building locally

Requires CMake ≥ 3.22 and a C++17 compiler (Visual Studio 2022 / Xcode 15 / GCC 11+). JUCE 8.0.10 is fetched automatically.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target GUNMAN_VST3
# optional test: renders guns with the factory library into ./render-out
cmake --build build --target GunmanRenderTest && ./build/GunmanRenderTest_artefacts/Release/GunmanRenderTest Library render-out
```

Use `-DGUNMAN_JUCE_DIR=/path/to/JUCE` to build against a local JUCE checkout.

## Licences

- Code: © silenTone, licensed under the **GNU GPL v3** (see `LICENSE`) – required because GUNMAN is built on JUCE under its GPLv3 option.
- Fonts: Pirata One, Cinzel, JetBrains Mono – SIL Open Font License (`Resources/Fonts/*OFL.txt`).
- Samples: Kenney (CC0), Oculus Audio Pack 01 (CC BY 4.0 – credit required), GUNMAN synthesis. Details in `Library/CREDITS.md`.
