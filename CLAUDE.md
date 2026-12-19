# TapparSAW

A free super saw synth plugin: a native FL Studio plugin and a VST3, for Windows and macOS. The owner (GitHub `derpmunster`, timezone Europe/Helsinki) uses FL Studio 2026.2 on Windows with the native FL version.

**Version 1.10.0 is done (the voice pack: four Vowel filters, ten vowel waves, eight Morph voices and a Voices category of 56 presets, on top of 1.9.3, which is 1.8.2 plus Axechops: 900 written bass, chord, lead and arp phrases on the Sequencer tab, with Flair; 1.9.1 makes a phrase follow its key's per-note bend, Mod X/Y, velocity and pan; 1.9.2 fixes keys lost to a phrase's opening rest and shortens the standalone app's sound delay; 1.9.3 shows the three Sequencer modes as cards and adds Play, Pause and Stop for a phrase). Read `dev/HANDOFF.md` first**: it has how to build and test here, what 1.4 to 1.10 changed, and what is open.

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
- Commit as `derpmunster <44649858+derpmunster@users.noreply.github.com>`. GitHub Actions only runs when started by hand: the owner does not pay for it. Test here (see the handoff), and before a release build and test with Visual Studio on the owner's PC through Remote Control (handoff, "Building on the owner's PC"). The Mac build has no machine to check it now.

## Quick checks
```
g++ -std=c++17 -O2 -w tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/et && /tmp/et     # from the repository root, about 90 s
python3 dev/show.py "Night Drive"                  # one preset, readable
python3 tools/finish_14.py "Night Drive"           # level and finish one freshly written preset (not twice: see the handoff)
```
