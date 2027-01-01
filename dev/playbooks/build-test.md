# Build and test

Read this to build, to choose the tests for a change, or to read GitHub's build. Real builds are GitHub's (Microsoft's compiler, a universal Mac build). On Linux the plugins are cross-compiled and run under Wine and GNUstep.

## The engine test: no SDK, no screen

From the repository root, because it reads `tests/state-*.bin`:

```sh
bash dev/enginetest.sh                 # all of it; ends with "<n> passed, 0 failed, <n> blocks", exit code 0
bash dev/enginetest.sh 200 219         # only the blocks that begin between these lines of tests/EngineTest.cpp
```

- Time: about two minutes on four free cores (its header). On two cores shared with other work the same test took 16 minutes, and three blocks half a minute (2026-12-31). It uses all cores and overwrites `/tmp/et`, where each block's output is `<line>.txt`: one run at a time.
- 378 checks in 1.25. Tests are named by their words, so find one with `grep -n "<words>" tests/EngineTest.cpp`.
- "multicore is faster" and the window test's "draws only what moves" measure time and fail on a busy machine. Run them alone before you look for a cause.
- The script gives the test the 1 MB of stack that a program has on Windows. "a process stopped with exit ..." is a crash, often a whole `Instrument` on the stack ([TRAPS](../TRAPS.md), T16). A plain g++ program has 8 MB here and hides that, so set the limit yourself:

```sh
g++ -std=c++17 -O2 -w tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/et1
(ulimit -s 1024; /tmp/et1) > /tmp/et1.txt; tail -1 /tmp/et1.txt      # "0 failed". Any other last line: it crashed on the way
```

## Everything else

In a new workspace make the folder first: `mkdir -p /tmp/b`. `buildfl.sh` and `fltest.sh` write into it and do not create it.

Once in a workspace (as root; names from Ubuntu 24.04, by the notes of 2026-12-29):

```sh
apt-get install wine wine64 xvfb imagemagick gnustep-devel gobjc++
pip install ziglang --break-system-packages
cmake -P fetch_sdk.cmake               # both SDKs into third_party/; then delete the fpsdk* it leaves in the root
```

| Command | What | Result for 1.25 |
| --- | --- | --- |
| `bash dev/wintest.sh` | Builds FL and VST3 plugins into `/tmp/b`, runs both pretend hosts and Steinberg's validator | 0 failed, 47 of 47 |
| `bash dev/fltest.sh "0 1 2"` | FL's window test in the three looks. **Needs the plugin built:** first `bash dev/buildfl.sh`. Pictures `/tmp/b/n<look>_*.png` | 195 passed |
| `bash dev/vsttest.sh` | Builds the VST3, host and validator. Not beside `fltest.sh 0`: both use `/tmp/fl0` | 36 passed, 47 of 47 |
| `bash dev/realhosts.sh` | After it: the VST3 in Carla and pluginval | |
| `bash dev/mactest.sh` | The Mac's window through GNUstep | 65 passed |
| `bash dev/machost.sh` | The Mac's FL version in a pretend FL | 23 passed |
| `bash dev/apptest.sh` | The player, the app, the app with a pretend sound card | 0 failed |
| `bash dev/fuzz/window.sh` | Words fit, every control answers a hand. No screen, no Wine | every line "0 failed" |
| `bash dev/fuzz/paint.sh` | The Mac's window drawn in parts against drawn whole | the same |
| `bash dev/fuzz/run.sh` | Damaged files, random hands, Undo, under sanitizers | the same |
| `bash dev/fuzz/hosts.sh` | Careless hosts, under sanitizers | the same |
| `bash dev/fuzz/threads.sh` | Window, audio and helpers under the thread checker | "0 warnings" |
| `bash dev/toolcheck.sh` | Every bench, tool and reel program still compiles against the engine | "every tool fits the engine"; without ziglang `tools/film.cpp` fails |
| `bash dev/old.sh`, `speed.sh`, `arm.sh` | [measure.md](measure.md) | |

The results are the notes', from `dev/LEDGER-125.md`. When this was written only `fuzz/window.sh` was run again (0 failed, three minutes on a busy machine), and nothing that needs Wine or GNUstep. A count far below means a test stopped early.

Which ones: `fl/` and `vst3/` see [hosts.md](hosts.md); `ui/` see [window.md](window.md#check); a release needs all.

### The full set for engine work

For a new parameter, choice, instrument or change of sound. A push without `[skip ci]` also runs the engine test, PlayerTest, FL's window test, the Mac's two and pluginval on GitHub. `vsttest.sh` and the rest run only by hand.

1. `bash dev/enginetest.sh`, and [PlayerTest](sound.md#rules-for-code-in-render) for memory in `render()`.
2. `bash dev/old.sh v<last release>` and `v1.16.0`, which has older flags and lists; then `WILD=1` and `LIST=1` ([measure.md](measure.md)).
3. The windows of all three: `bash dev/buildfl.sh && bash dev/fltest.sh "0 1 2"`, `bash dev/vsttest.sh`, `bash dev/mactest.sh`; words and controls: `bash dev/fuzz/window.sh`.
4. Other sample rates: `dev/bench/rates117.cpp` at 44100, 96000 and 192000.
5. False tones, for waves, filters and distortions: `dev/bench/alias117.cpp`. It leaves out real instruments.
6. Load: `bash dev/speed.sh v<last release>`. `bash dev/toolcheck.sh`, and after `Simd.h` `bash dev/arm.sh`.

If a window test clicks past its controls, a picture run has left Wine's window at another size: `fltest.sh`, `vsttest.sh` and `wintest.sh` set it back to 100 % themselves. If "Save makes a new category" hangs on Windows, remove `Documents/TapparSAW/Presets` from the run before.

## GitHub

Every push builds and tests Windows and Mac and makes zips, reel and installers, unless its message has `[skip ci]`. In the message `[pictures]` adds pictures of the window and of the installers' pages, `[video]` the videos. By hand:

```sh
gh api -X POST repos/derpmunster/TapparSAW/actions/workflows/build.yml/dispatches -f ref=<branch> -f 'inputs[look]=["plain","walls"]'
gh api "repos/derpmunster/TapparSAW/actions/runs?head_sha=$(git rev-parse HEAD)" --jq '.workflow_runs[0].id'
bash dev/ci.sh <run id>                       # waits up to nine minutes, then says how each step stands, done or not, with the errors of failed jobs. A release takes longer: run it again
python3 dev/logpics.py <job id> <folder>      # pictures out of a job's log
```

- A new push to a branch **cancels** the check build of the push before.
- `look` runs one check in place of everything else: `plain`, `walls` (memory walls), `read` (Microsoft's reading of the code), `pluginval 60 1 4`, `speed v1.24.0`, `mac-speed v1.24.0`, `pictures`, `mac-pictures`, `mac-walls`. All are described at the top of `.github/workflows/build.yml`.
- A cloud workspace cannot download artifacts (their host is blocked): pictures come through the log, zips through a draft release.
- `setup-mac-silicon` may find no free machine. The run then reads "failure" though no test failed. A release does not wait for it: look at that job yourself.

**Nothing is installed or tested on the owner's PC**, and nothing goes into the owner's FL Studio without a yes. The installer tests install and remove for real: they run on GitHub's machines only.

## A complete answer or change also covers

- Which tests ran, with their counts, and which could not run here.
- A test that failed on a busy machine, run again alone.
- Both systems and both processors, `setup-mac-silicon` looked at by itself.
- For documentation: `python3 dev/check_docs.py` and `[skip ci]`; for anything else no `[skip ci]` in the last commit of the push, or nothing is built.
