# TapparSAW

A retro super saw synth for Windows, as a VST3 and as a native FL Studio plugin.

- Seven-voice super saw stack, second oscillator, sub and noise
- Drawable waveforms, with a harmonics editor
- Eleven filters in four characters
- Morph: presses the changing tone of a WAV, MP3 or recording onto the synth
- 16-step sequencer, 90 presets
- Distortion, phaser, chorus, delay and reverb
- Voices spread over several processor cores

The FL Studio version adds slide notes, per-note pitch, and Mod X / Mod Y from the piano roll.

## Layout

| Folder | What |
| --- | --- |
| `engine/` | All sound code. No plugin-format types |
| `ui/` | The window, shared by both versions |
| `fl/`, `vst3/` | Thin wrappers for each format |
| `tests/` | Engine measurements and small test hosts |

## Build

Windows with Visual Studio 2022 (C++ tools), CMake and git:

    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release

The plugins land in `build/out`. The FL Studio and VST3 SDKs are downloaded on the first run.

MIT licensed, see `LICENSE` and `CREDITS.md`. This project is not affiliated with or endorsed by Tappara, Image-Line or Steinberg.
