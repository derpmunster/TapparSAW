# TapparSAW

A free synth for FL Studio and VST3: big super saws, modelled pianos, brass and strings, and real instruments in Morph (the owner's description since 2026-12-21; it was "a super saw synth"). A native FL Studio plugin and a VST3, for Windows and macOS. The owner (GitHub `derpmunster`, timezone Europe/Helsinki) uses FL Studio 2026.2 on Windows with the native FL version.

**Version 1.14.0 is built and waits as a draft release for the owner's tests (1.13.0 plus electric guitars fitted to real players' recordings instead of a sound font, 170 guitar solos written by hand in `tools/solos_114.txt`, 61 rock riffs with better mutes and stops, and Mac files that run on macOS 10.15 again; dev/HANDOFF.md "1.14.0"; no further guitar changes until the owner has tested it). Version 1.13.0 was published on 2026-12-22 (1.12.0 plus a new look for the whole window, dev/HANDOFF.md "1.13: the window's look", four guitar amps among the distortions, Drop D and DADGAD tunings, eight named guitar sounds, 1,263 presets in all, and every guitar model and performance style worked over in 59 measured cycles, dev/LEDGER-113.md; 1.12.0 is 1.11.2 plus a guitar engine, `engine/Guitar.h`: ten modelled guitars from nylon to a hollow-body jazz box, ukulele, mandolin and banjo, with strums, palm mutes, dead notes and hammer-ons, 200 guitar presets under a Guitars subcategory for 1,253 in all, and the piano's bass and hard hits reworked; 1.11.2 is 1.11.1 with pianos closer still to real ones: stereo, each piano's own case sound on Body, the grand's undamped top strings on Resonance, and ten presets by microphone place and lid; 1.11.1 is 1.11.0 with acoustic pianos that sound acoustic: each partial fades its own way, string beats, brighter bass, audible hammer and soundboard; 1.11.0 is real instruments: 24 modelled pianos, electric pianos, plucked strings, brass, bowed strings and woodwinds in place of Osc 1, a Keys category, 359 new presets for 1,076 in all (1,086 since 1.11.2), the window rebuilt around a Presets page, and FL Studio's two rows on the app's computer keyboard; 1.10.2 is 1.10.1 plus velocity keys, a sustain key and key letters for the standalone app's computer keyboard; 1.10.1 is 1.10.0 with distortion used more sparingly in the presets; 1.10.0 is the voice pack: four Vowel filters, ten vowel waves, eight Morph voices and a Voices category of 56 presets, on top of 1.9.3, which is 1.8.2 plus Axechops: 900 written bass, chord, lead and arp phrases on the Sequencer tab, with Flair; 1.9.1 makes a phrase follow its key's per-note bend, Mod X/Y, velocity and pan; 1.9.2 fixes keys lost to a phrase's opening rest and shortens the standalone app's sound delay; 1.9.3 shows the three Sequencer modes as cards and adds Play, Pause and Stop for a phrase). Read `dev/HANDOFF.md` first**: it has how to build and test here, what 1.4 to 1.14 changed, and what is open.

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
- The repository is public since 2026-12-19 (the owner's choice): keep secrets and personal details out of it.
- Commit as `derpmunster <44649858+derpmunster@users.noreply.github.com>`. Every push builds and tests Windows and Mac on GitHub (free for a public repository; `[skip ci]` in the message skips it). A release is two zips made by GitHub, `TapparSAW-<version>-Windows.zip` and `TapparSAW-<version>-Mac.zip`, and always the version's demo reel with its timings (`dev/reel.sh`; handoff, "Releases"). Test here first (see the handoff). Nothing goes into FL Studio on the owner's PC without his yes.

## Quick checks
```
g++ -std=c++17 -O2 -w tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/et && /tmp/et     # from the repository root, about 90 s
python3 dev/show.py "Night Drive"                  # one preset, readable
python3 tools/finish_14.py "Night Drive"           # level and finish one freshly written preset (not twice: see the handoff)
```
