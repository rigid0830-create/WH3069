# WH3069 — White House Audio

Stereo limiter/compressor plug-in modelled from a reference hardware unit
(captures measured 2025-12-25), with behaviour also calibrated toward
published reference specifications. Diode-bridge style compression,
stepped threshold / ratio / recovery, stereo link, 31 presets, realistic
hardware-style panel.

![WH3069 panel](docs/panel.png)

## Download

Go to **[Releases](../../releases)** and download the installer for your system:

- **Windows (64-bit):** `WH3069-v1.1-Setup.exe` — installs the VST3 to
  `C:\Program Files\Common Files\VST3\WH3069.vst3`. Rescan plug-ins in your DAW.
- **macOS (Apple Silicon + Intel):** `WH3069-v1.1.pkg` — installs VST3 to
  `/Library/Audio/Plug-Ins/VST3/` and AU to `/Library/Audio/Plug-Ins/Components/`
  (Logic Pro uses the AU). Rescan plug-ins in your DAW.

> **Unsigned installers:** neither installer is code-signed yet (no paid
> Windows code-signing certificate / Apple Developer ID). Windows SmartScreen:
> **More info > Run anyway**. macOS Gatekeeper: right-click the pkg > **Open**,
> or run `xattr -dr com.apple.quarantine WH3069-v1.1.pkg` in Terminal.

使用說明書（繁體中文）：[docs/WH3069-V1.0-使用說明書.pdf](docs/WH3069-V1.0-使用說明書.pdf)

## Features

- Per channel: Limit Threshold +4..+15 dBu, Recovery 50/100/200/800/A1/A2,
  Attack Fast/Slow; Compress Threshold -20..+10 dBu, Recovery
  100/400/800/1500/A1/A2, Gain 0..20 dB, Ratio 1.5/2/3/4/6:1.
- Stereo Link (all controls incl. IN/bypass follow), mono/dual-mono operation,
  external sidechain control switch, GR meters, power switch (meter lamps off).
- 31 factory presets (Mix Bus, Drums, Bass, Vocals, Instruments, Mastering…),
  see [docs/PRESETS.md](docs/PRESETS.md).
- Resizable editor, size remembered between sessions.

## Build from source

Requires CMake ≥ 3.22 and a C++17 compiler. JUCE 8.0.4 is fetched automatically.

```bash
# Windows (Visual Studio 2022)
cmake -S WH3069 -B WH3069/build -G "Visual Studio 17 2022" -A x64
cmake --build WH3069/build --config Release

# macOS (Xcode; universal VST3 + AU, ad-hoc signed, then .pkg)
bash mac/build-mac.sh
bash mac/build-mac-pkg.sh
```

Measurement notes: [docs/MEASUREMENTS.md](docs/MEASUREMENTS.md) ·
Version history: [docs/VERSIONS.md](docs/VERSIONS.md)

## Notes

- Free to use, no warranty. Built with JUCE (see JUCE licensing terms).
- Independent project by White House Audio, modelled from the author's own
  hardware unit and published reference specifications.
