# TapparSAW

A retro super saw synth for Windows and macOS, as a VST3 and as a native FL Studio plugin.

- Super saw stacks on three oscillators, sub and noise
- Drawable waveforms, with a harmonics editor
- Eleven filters in four characters
- Morph: presses the changing tone of a WAV, MP3 or recording onto the synth
- Three oscillators with stereo separation and unison: 1 to 16 voices, four spacings, chord stacks, phase lock, voice drift
- Six effects in any order, with a three-band compressor
- Sequencer with patterns of 1 to 16 steps, 380 presets, your own presets, undo for everything
- Mono, legato and poly modes, velocity, tempo-synced LFO, per-note expression in VST3
- Classic, Dark and Light looks
- Distortion, phaser, chorus, delay and reverb
- Voices spread over several processor cores

The FL Studio version adds slide notes, per-note pitch, and Mod X / Mod Y from the piano roll.

## Layout

| Folder | What |
| --- | --- |
| `engine/` | All sound code. No plugin-format types |
| `ui/` | The window: shared code plus a thin layer for each system |
| `fl/`, `vst3/` | Thin wrappers for each format |
| `tests/` | Engine measurements and small test hosts |

## Build

Every push to GitHub builds both systems (`.github/workflows/build.yml`). Download the results from the run's page.

Windows needs Visual Studio 2022 (C++ tools), CMake and git:

    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release

macOS needs Xcode and CMake:

    cmake -S . -B build "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
    cmake --build build
    ctest --test-dir build

The plugins land in `build/out`. The FL Studio and VST3 SDKs are downloaded on the first run.

MIT licensed, see `LICENSE` and `CREDITS.md`. This project is not affiliated with or endorsed by Tappara, Image-Line or Steinberg.
