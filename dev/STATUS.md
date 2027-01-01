# Status

What is released, what is open and what waits for the owner. As of 2026-12-31.

## Where things stand

- **Latest release:** `gh api repos/derpmunster/TapparSAW/releases --paginate --jq '[.[] | select(.draft == false and (.tag_name | startswith("v")))][0].tag_name'`. Don't use GitHub's "latest": it can be a NiilBongo release of before the split.
- **Version in the code:** the line `project(TapparSAW VERSION ...)` in `CMakeLists.txt`. Higher than the latest release: a release is being prepared.
- **Not released yet:** `git fetch --tags && git log --oneline $(git describe --tags --match 'v*' --abbrev=0)..HEAD`. When this was written that was documentation only.
- **What each version brought:** 1.17 to 1.25 in [HISTORY-117.md](HISTORY-117.md), older ones in [HISTORY.md](HISTORY.md).
- **Work goes on in `tapparsaw-1.17`**, whatever the version is called (owner, 2026-12-31). `main` follows releases: it moves forward when the owner has published.

| Other branches | What they are |
| --- | --- |
| `claude/project-thread-5ipa0n`, `-n8ykvo`, `-wymxut` | Merged, nothing new in them |
| `docs/ai-first` | This documentation, merged by pull request 2 |
| `claude/project-thread-nd1dmq` | The line of 1.4 to 1.16. Pull request 1 is closed, its fix is in |
| `crash-check` | A one-time check of 1.0, done |
| `claude/project-thread-ecg3ys` | NiilBongo before it left: an archive that is still needed |

The owner wants no branch, tag or draft deleted. **Drafts that must never be published:** 1.10.0, 1.10.1, 1.11.2 and 1.19.0.

## Waits for the owner

| | Question | Recommendation | Blocks |
| --- | --- | --- | --- |
| Q1 | What comes next? No next version is planned: the picks for analog, digital and keys sounds are all built | Ask before you begin a version | New features |
| Q2 | The preset Circuit Choir (1.23) never got an answer | Leave it out until asked | One preset |

## Ideas, none begun, none approved

A lock that keeps the Sequencer's steps when another preset is picked; TapparSAW's presets in FL's own browser; a list of programs in the VST3; Enter in the search box loads the first hit; FL's Release of a single note; sostenuto and soft pedal for the pianos; an Audio Unit for Logic; a small automation section (the owner: "let's leave that for later").

## Never tried by a person

- FL Studio on a real Mac, and the Mac package against macOS's App Management.
- MPE in the real Ableton Live.
- Noise Hit (1.18): the owner has not said how it sounds.

## Known faults, not fixed

- `dev/counts.py` is broken ([TRAPS](TRAPS.md), T20). `dev/level.py` has 1.25's preset names in it.
- `tools/licks_116.py` promises that a lick may be added at the end of its text; that moves the piano parts (T3).
- No test compares the order of parameters with a release, nor the installers' IDs outside GitHub.
- Known faults of single guitars: `dev/LEDGER-113.md`, "What is left, worst first". Some were mended in 1.14 to 1.16.
