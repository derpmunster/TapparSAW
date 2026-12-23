# TapparSAW

A free super saw synth plugin: a native FL Studio plugin and a VST3, for Windows and macOS. The owner (GitHub `derpmunster`, timezone Europe/Helsinki) uses FL Studio 2026.2 on Windows with the native FL version.

**Version 1.6.0 is done (the keyboard under the window, pitch and mod wheels, the app's tempo box). Read `dev/HANDOFF.md` first**: it has how to build and test here, what 1.4 to 1.6 changed, and what is open.

## Where things are
- `engine/` the synth, C++17, no plugin types. `fl/` and `vst3/` are thin wrappers (FL SDK, Steinberg VST3 SDK, no JUCE); `app/` is the standalone Windows app. `ui/` is one window drawn in GDI+ calls: real GDI+ on Windows, an AppKit shim (`ui/MacGdi.h`) on the Mac.
- `tools/` the scripts that made the presets and Morph instruments, kept as a record. `tests/` run in CI. `dev/` working notes, measuring bench and build scripts.
- `docs/TapparSAW Users Guide.pdf` is exported from the online guide, see the handoff.

## Rules that must hold
- **Never recreate the Tappara hockey club's logo anywhere**, not in the window, the guide, pictures or code. Colours and general design elements only.
- Parameters are saved by position: only ever append to the end of `enum Param` in `engine/Params.h`, with matching entries in `kParams[]` and `ui/Hints.h`. Projects saved with older versions must keep loading and sounding the same; `from13()` and the tests with `tests/state-*.bin` guard that.
- The VST3 ID `0x5A1D7C3E,0x94B24F60,0xA7E3518C,0x2F6D09B1` never changes.
- `third_party/flsdk/` and `third_party/vst3sdk/` are fetched by `fetch_sdk.cmake` and stay out of the repository.
- Recordings and code that ship must have a free licence (Morph instruments are made from CC0 libraries, see `CREDITS.md`).
- Every new feature goes into the user's guide, for both Windows and Mac.
- Simple beats clever: professional, easy to use, no bloat. Keep CPU and memory low.
- The repository stays private until the owner decides to publish.
- Commit as `derpmunster <44649858+derpmunster@users.noreply.github.com>`; add `[skip ci]` for notes, docs and unfinished work, since every other push builds Windows and Mac.

## NiilBongo
The drum and percussion synth in `niilbongo/`: its own engine, window, kits and grooves. It shares `installer/`, `fetch_sdk.cmake`, the build and a few files of `ui/` with TapparSAW. Its notes are in `dev/HANDOFF.md`, in the sections that begin with "NiilBongo".
- It ships no recordings: every sound is synthesized. No brand or drum machine names anywhere in it.
- Its IDs never change: the VST3 ID `0xFDD78CC9,0xD999436C,0xAACBF327,0x4BAAEF2D`, and the installers' IDs, by which Windows and macOS know an installed version: Windows `{06D01360-4432-4D6D-90C4-E30E733BA475}`, Mac `com.niilbongo.pkg`.
- Kit, groove and pad numbers, models, the fields of a layer and a pad, and host parameters are only ever appended to, and an existing model or groove keeps its sound: old projects must play as they did.
- A release is six files made by GitHub: the installers `NiilBongo-<version>-Windows-Setup.exe` and `NiilBongo-<version>-Mac.pkg` (the owner's rule since 2026-12-22: in every release), `NiilBongo-<version>-Windows.zip` and `-Mac.zip` with the same files, and the version's groove reel with its timings. The build makes a draft; the owner publishes it.

## Quick checks
```
g++ -std=c++17 -O2 -w tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/et && /tmp/et     # from the repository root, about 90 s
python3 dev/show.py "Night Drive"                  # one preset, readable
python3 tools/finish_14.py "Night Drive"           # level and finish one freshly written preset (not twice: see the handoff)
```
