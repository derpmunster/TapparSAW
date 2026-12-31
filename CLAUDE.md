# TapparSAW

A free synth for trance, house and other electronic music: super saws, acid and gritty synths, modeled pianos and guitars, and real instruments in Morph. A native FL Studio plugin and a VST3 for Windows and macOS, and a Windows app. C++17, no JUCE, MIT license.

The owner is GitHub `derpmunster` (timezone Europe/Helsinki) and plays the native FL version on Windows. Work goes on in the branch `tapparsaw-1.17`, whatever the version; `main` follows releases. What is released and open: [dev/STATUS.md](dev/STATUS.md).

NiilBongo, the drum synth, left this repository on 2026-12-31 for `derpmunster/NiilBongo`. Its old branch, tags and releases stay here as an archive.

## Read this for that task

| Task | Read |
| --- | --- |
| Find your way in the code: parts, signal path, threads, saved state, generated files | [dev/ARCHITECTURE.md](dev/ARCHITECTURE.md) |
| Add or change a parameter, or a choice in any list | [dev/playbooks/parameters.md](dev/playbooks/parameters.md) |
| Add an instrument, filter, effect or Morph sound; guitars, basses, pianos | [dev/playbooks/instruments.md](dev/playbooks/instruments.md) |
| Add or change presets, phrases, licks | [dev/playbooks/presets.md](dev/playbooks/presets.md) |
| Change how something sounds, or any code in `engine/` | [dev/playbooks/sound.md](dev/playbooks/sound.md) |
| FL Studio, VST3, the app, automation, MIDI | [dev/playbooks/hosts.md](dev/playbooks/hosts.md) |
| The window: controls, drawing, texts, keys | [dev/playbooks/window.md](dev/playbooks/window.md) |
| Build, choose tests, read GitHub's build | [dev/playbooks/build-test.md](dev/playbooks/build-test.md) |
| Prove that sounds are unchanged; load, levels, benches | [dev/playbooks/measure.md](dev/playbooks/measure.md) |
| Release; reel, videos, user's guide, installers | [dev/playbooks/release.md](dev/playbooks/release.md) |
| Carry a fix to or from another product | [dev/playbooks/carry-over.md](dev/playbooks/carry-over.md) |
| Something is wrong: other sounds in old projects, bursts, full-strength notes in FL, crashes only on real Windows, a tool that stops | [dev/TRAPS.md](dev/TRAPS.md), by symptom |
| Why is it like this? Before you undo a choice | [dev/DECISIONS.md](dev/DECISIONS.md) |
| How a number was found; the owner's exact words | [dev/INDEX.md](dev/INDEX.md), the diaries by topic. Never read them whole |

## Rules that must hold

**A request against one of these rules,** the owner's too: say what would be lost, offer a safe way, and go on only after a second yes. (Owner, 2026-12-31.)

People's songs depend on 1 to 5. "No test" means that only you can catch the mistake.

1. **Parameters: append at the end of `enum Param`, never insert, remove, rename or reorder.** Projects store values by position, hosts automate by it. Each needs a row in `kParams[]` and in `ui/Hints.h`, and a default that is the old sound. A released one keeps its range, kind and default too. Guard: the engine test on old states catches a shift among older parameters; no test holds the newest ones, names, ranges or defaults.
2. **Lists of choices: append at the end only, and check `lastThen()` first.** A list that grows for the first time since 1.16 needs its old length there, or projects saved up to 1.16 open with other choices, as in 1.24.0. The [recipe](dev/playbooks/parameters.md#add-a-choice-to-a-list) says which lists need it. Guard: "every list of every version before 1.17 is read by the length it had".
3. **Values go to and come from a host through `hostSees()` and `byHost()`,** because a project remembers the lists its automation was made with. Guard: "an automation clip on a list means the same entries in an older project".
4. **Older projects sound the same to the sample.** A change of sound is switched, and begins when a preset is picked anew. Guard, by hand: `bash dev/old.sh v<last release>`; [what it cannot see](dev/playbooks/measure.md#what-oldsh-cannot-see).
5. **IDs never change:** VST3 `0x5A1D7C3E,0x94B24F60,0xA7E3518C,0x2F6D09B1`; Windows installer `{171233F2-E058-409E-8687-0EFDD34FF97C}`; Mac package `com.tapparsaw.pkg`. Projects, updates and removal find the plugin by them. Guard: OpenTest, on GitHub, fails when the VST3's changes alone; none for the installers', whose tests read the ID from the same file.
6. **No preset gets a new or changed sound before the owner has picked it** (owner, 2026-12-23). No test.
7. **Phrases, licks and Morph sounds are saved by number, so a number must never move.** A new lick at the end of its text file does move the piano parts: read [presets](dev/playbooks/presets.md#phrases-and-licks). Guard: the engine test holds the names of the first 900 phrases; `old.sh` over all presets shows moved licks and piano parts.
8. **Don't run old scripts in `tools/`** because they look useful: many change presets again each time. The ones in use are named in the playbooks. **Never regenerate `engine/Bodies.cpp`.** No test.
9. **`render()` allocates nothing, builds no strings, opens no files.** Guard for memory: PlayerTest, "making sound never asks the system for memory"; none for the rest.
10. **Never recreate the Tappara hockey club's logo,** in the window, guide, pictures or code. Colors and general design only (owner).
11. **Everything that ships has a free license.** Recordings are measured, never shipped, but for Morph's CC0 sources (`CREDITS.md`). The SDKs in `third_party/flsdk/` and `third_party/vst3sdk/` are fetched and stay out of the repository.
12. **Users read US English and are sent to https://eetusalin.fi/projects/tapparsaw/, not to GitHub** (owner, 2026-12-26 and 12-29). Links that download a file straight away are fine; the README may link to GitHub for building and source code. No brand, song or artist names in presets and phrases.
13. **Every new feature goes into the user's guide,** for Windows and Mac.
14. **The repository is public:** no secrets, private links or personal details.
15. **Nothing is released without the owner's yes, and only the owner publishes.** Nothing goes into FL Studio on the owner's PC without a yes, and no installer or test runs there.

Simple beats clever: professional, easy to use, no bloat, low CPU and memory.

## Build and test (Linux, from the repository root)

```sh
bash dev/enginetest.sh                 # the engine, no SDK: "<n> passed, 0 failed". 2 minutes on four free cores, over 10 on two busy ones
bash dev/enginetest.sh 200 219         # only the blocks between these lines of tests/EngineTest.cpp, half a minute
bash dev/old.sh v1.25.0                # do projects of that version sound the same? ends with "0 not"
bash dev/fuzz/window.sh                # the window's words and controls, no screen: every line "0 failed"
g++ -std=c++17 -O2 -w tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/et1 && /tmp/et1 | grep -c ^FAIL     # the same test as one program: 0
python3 dev/show.py "Night Drive"      # one preset, readable
```

"multicore is faster" may fail on a busy machine: run it alone. The plugins need Wine and more: [build-test](dev/playbooks/build-test.md). Every push builds and tests on GitHub's Windows and Mac, unless the message has `[skip ci]`: use that for documentation only. Commit as `derpmunster <44649858+derpmunster@users.noreply.github.com>`.

## Update with your change, in the same commit

| Change | Document |
| --- | --- |
| Anything a user notices | `dev/release-notes.md`; text for the guide in `dev/run-<version>/` |
| A part, a thread, saved state, a generated file | `dev/ARCHITECTURE.md` |
| Steps that no longer fit | Their playbook |
| Something decided, by the owner or by measurement | `dev/DECISIONS.md` |
| A mistake that cost time | `dev/TRAPS.md` |
| Released, merged, or a question answered | `dev/STATUS.md` |
| What you measured and tried | A diary `dev/LEDGER-<version>.md`, with a line in `dev/INDEX.md` |

Then run `python3 dev/check_docs.py`, a second: dead paths, missing symbols, versions and counts that disagree.

## Relatives

Code is shared by copy, and fixes are carried by hand, both ways (owner, 2026-12-31). Name a fix to shared code in your report, with the products it may concern.

- **NiilBongo:** the window's system layer (`ui/Platform*`, `ui/MacGdi.h`), the typeface, `installer/`, `fetch_sdk.cmake`. Put a change to these into a commit of its own.
- **Jousimies, Vaskikas, Pelimanni:** their effects come from `engine/Simd.h`, `Compressor.h` and `Effects.h`, their phrase player, parts of the FL wrapper and the Browser from here.
- **Takatalvi:** laws of its strings, and the Windows installer. **ÄfÄX:** the eleven filters of 1.4, written anew.
