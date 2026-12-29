# TapparSAW

A free synth for FL Studio and VST3: big super saws, acid and gritty synths, modelled pianos and guitars, and real instruments in Morph (the owner's description since 2026-12-21; it was "a super saw synth"). A native FL Studio plugin and a VST3, for Windows and macOS. The owner (GitHub `derpmunster`, timezone Europe/Helsinki) uses FL Studio 2026.2 on Windows with the native FL version.

**Version 1.23.0 was published on 2026-12-29, from the branch `claude/project-thread-5ipa0n`; `tapparsaw-1.17` is the branch where work goes on, and it takes this version in. Read `dev/HANDOFF.md` first**: it has how to build, test and release here, what 1.17 to 1.23 changed, and what is open. What each version up to 1.16 brought and why is in `dev/HISTORY.md` ("The versions in short" at its top); what is new in the coming one, in `dev/release-notes.md`.

## Where things are
- `engine/` the synth, C++17, no plugin types. `fl/` and `vst3/` are thin wrappers (FL SDK, Steinberg VST3 SDK, no JUCE); `app/` is the standalone Windows app. `ui/` is one window drawn in GDI+ calls: real GDI+ on Windows, an AppKit shim (`ui/MacGdi.h`) on the Mac.
- `installer/` the Windows and Mac installers, shared with NiilBongo except for `installer/tapparsaw/`. Its README says what goes where.
- `tools/` the scripts that made the presets and Morph instruments, kept as a record. `tests/` run in CI. `dev/` working notes, measuring bench and build scripts.
- `docs/TapparSAW Users Guide.pdf` is exported from the online guide, see the handoff.

## Rules that must hold
- **Never recreate the Tappara hockey club's logo anywhere**, not in the window, the guide, pictures or code. Colours and general design elements only.
- Parameters are saved by position: only ever append to the end of `enum Param` in `engine/Params.h`, with matching entries in `kParams[]` and `ui/Hints.h`. Projects saved with older versions must keep loading and sounding the same; `from13()`, `lastThen()` and the tests with `tests/state-*.bin` guard that. An entry of a list that a host's automation moves goes through `Instrument::byHost()` and `hostSees()`, so that clips of older projects keep their meaning when a list grows. A list of choices may grow at its end: since 1.17 a saved state says how long each list was, so no new `from…()` is needed for it.
- The VST3 ID `0x5A1D7C3E,0x94B24F60,0xA7E3518C,0x2F6D09B1` never changes. Nor do the installers' IDs, by which Windows and macOS know an installed version: Windows `{171233F2-E058-409E-8687-0EFDD34FF97C}`, Mac `com.tapparsaw.pkg`.
- `third_party/flsdk/` and `third_party/vst3sdk/` are fetched by `fetch_sdk.cmake` and stay out of the repository.
- Recordings and code that ship must have a free licence (Morph instruments are made from CC0 libraries, see `CREDITS.md`).
- Every new feature goes into the user's guide, for both Windows and Mac.
- Simple beats clever: professional, easy to use, no bloat. Keep CPU and memory low.
- **The website is where people go** (the owner's rule since 2026-12-29): eetusalin.fi/projects/tapparsaw and /projects/niilbongo have the downloads and the information. The guides, release notes, readmes in the zips, installers, the window and the reels (their end cards too) send people there. Links that download a file straight away are fine; a link to this repository, its releases or its issues is not. The only one is under Source on the website's project pages.
- The repository is public since 2026-12-19 (the owner's choice): keep secrets and personal details out of it.
- Commit as `derpmunster <44649858+derpmunster@users.noreply.github.com>`. Every push builds and tests Windows and Mac on GitHub (free for a public repository; `[skip ci]` in the message skips it). A release is eight files made by GitHub: the installers `TapparSAW-<version>-Windows-Setup.exe` and `TapparSAW-<version>-Mac.pkg` (the owner's rule since 2026-12-22: in every release), `TapparSAW-<version>-Windows.zip` and `-Mac.zip` with the same files, the version's demo reel with its timings (`dev/reel.sh`; handoff, "Releases"), and the reel as a video and an upright short (`dev/video.sh`, the owner's rule since 2026-12-28). A build that can't make and test both installers makes no release. Test here first (see the handoff). Nothing goes into FL Studio on the owner's PC without their yes, and no installer or test runs there.

## Quick checks
```
g++ -std=c++17 -O2 -w tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/et && /tmp/et     # from the repository root, about 90 s
python3 dev/show.py "Night Drive"                  # one preset, readable
python3 tools/finish_14.py "Night Drive"           # level and finish one freshly written preset (not twice: see the handoff)
```
