# TapparSAW 1.4: where it stands and how to finish it

Written 18 December 2026, 12:00 Helsinki time, when the work moved from a long chat into the TapparSAW project. The last finished version is **1.3** (commit `245b08d`). Everything after it on `main` is 1.4, unfinished: engine and window are complete, the presets are being reworked, then come tests, guide, version number, builds and the package.

## What the owner asked for in 1.4
In their words where it matters:
1. "The presets need a bit of work still, many of them have too many rough edges to be mix ready. Also, in general generating a useful sound is still quite difficult"
2. "The morph feature is especially hard to make useful"
3. "users should be able to configure the ranges for the tri-band compressor"
4. "let's add eq as an effect as well, and move the effects to a new tab with more room for controls"
5. "the main tabs can be "Synth" "Sequencer" "morph" and "FX""
6. "once all features are added and modified, let's rework the presets once again, with emphasis for ready to mix sounds that sound pleasant but have character and are unique. under synth we want a lot more supersaw heavy sounds, as well as for pads and bass, lets add 20 more supersaw sounding presets to those" (read as 20 each in Synth, Pad and Bass: 60)
7. Earlier for 1.4: chords drive mono sequences; MIDI controller profiles incl. Roland/Cakewalk A-PRO in a drop-down, FL's own controller by default; velocity to cutoff; envelope times 0 to 60 s; save/load waves, Super Saw wave and Invert on all three oscillators; more distortion types; chorus types after classic synths, not named exactly after them; free delay time, delay feedback filters with cutoff and reso, stereo/mono/ping-pong; reverb "Air" (more air, less low end in the reverb); compressor presets; phaser pan; filter LFO choice and LFO 2 and 3; more Morph presets, more granular and natural, "almost like physical modeling is the target".

They are often away: decide alone, ask nothing that can wait, finish, then send one short summary with the Windows zip. They answer "Tool loaded." sometimes: that is not a request.

## Done (all on `main`)
- Engine: cleaner oscillators (4-point BLEP), sliding filter coefficients, even note starts, new reverb, 12 dB low cut, clean limiter, Morph rebuilt (one slider from synth to instrument, 33 built-in instruments, bodies that ring), EQ, shape knobs, wider compressor splits, sound maker (`engine/Maker.h`: new sound, vary, polish, turn a recording into a sound).
- Window: four tabs, strip under every tab (NEW SOUND, SHAPE, OUT), FX page with draggable tiles, EQ curve with spectrum, compressor with draggable borders, Morph page with roles.
- **Pitch envelope** (new today): it always lands on the note now. Before, the filter envelope's sustain kept the note out of tune while held (Hoover Classic a fifth, Speed Garage Warp 2.7 semitones). Projects from before 1.4 keep the old behaviour through `Synth::leaning`, saved as bit 1 of the flags in the state.
- Presets: 60 super saws (`tools/presets_14_saws.py`), 95 Morph presets on the rebuilt engine, 36 of them on the new instruments (`tools/presets_14_morph.py`), 144 alike, thin or dated sounds rewritten (`tools/presets_14_rework.py`, shorthand in `tools/recipes.py`), six new drawn waves, the whole library finished once by `tools/finish_14.py`. 480 presets + Init.

## Done on 18 December, in the project thread (branch `claude/project-thread-nd1dmq`)
All six steps below are done. 1.4.0 is built: GitHub run 50289968813 passed on Windows and Mac (artifacts `TapparSAW-Windows`, `TapparSAW-macOS`), and `TapparSAW-1.4-Windows.zip` (from the cross-compiled build) was sent to the owner. The real Windows build found two things the cloud box did not: MSVC wants a lambda capture for a local `constexpr` (made `static` in `Voice.h`), and a `long` is 32 bits on Windows (the envelope-time test overflowed). `EngineTest.exe` cross-compiled with `-D_USE_MATH_DEFINES` and run under Wine from the repository root catches the second kind (120 passed).
- Presets: `polish()` levelled wrong because the distortion kept its state over `flush()`/`setSampleRate` (Tube, Tape and Fold start with a curve integral that is not 0). Fixed in `Effects.h` (`dType = -1` in `flush`): this was also a real burst on the first note after FL Studio's transport stops. `polish()` now listens until two takes agree. Whole library re-levelled with `tools/finish_14.py --level`; 30 quiet, sharp or look-alike sounds reworked in `tools/presets_14_fix.py`. `--level` and `--polish` are safe to repeat; a plain run is not.
- Window: blemishes fixed. The owner found 1.3 sluggish: the window now draws again only what changed (per-control looks, damage boxes, a DIB canvas on Windows); FakeHost checks it pixel-exact against a full redraw in all skins, on the FX page and at 125 %.
- Tests: the 1.4 engine tests are in `tests/EngineTest.cpp`; `MacPanelTest.mm` follows the four tabs. All pass: engine, FL and VST3 stand-in hosts, validator 47/47, Mac window, skins 0 to 2.
- Guide rewritten for 1.4 with ten new pictures (`dev/pictures/Shots.cpp`, at 150 % on a big Xvfb screen) and exported to `docs/`. README, CREDITS (33 recordings) and version 1.4.0 updated.

## Next, in this order (as written at the handoff)
1. **Finish the presets.**
   - Some rewritten sounds came out far too quiet: Sync Pluck −38 dB, Sync Style −32, Noise Tick −34, Afro Marimba −28, Tick Tock −28, House Organ, Club Organ, Percussive Organ, Dub Echoes, Psy Pulse (targets are `kLoudness` in `Maker.h`). Two causes: band-pass plucks whose envelope opens the filter away from the sound (use a State LP, less envelope), and **`polish()` ends on the wrong volume for several** (Sync Pluck was turned *down* to −3.7 dB, Club Organ to −8.1, Afro Marimba to −8.1, though they were too quiet and had peaks under 0.4). Find out why: it is the same function the shipped "New sound" button uses. `dev/bench/why.cpp` shows one preset with parts switched off.
   - Other sounds with trouble left: Melodic Techno Veil, Dark Cinema, Bubble Bath, Muted Brass Morph, First Snow, Glitter Field, Thin Cutter, Metal Pluck, Muted Horn Solo. Metal Comb: lower `O2Level` to about .22.
   - Pairs still too alike (`dev/bench/near.cpp`, 87 pairs under 5.5 dB, was 185): Distorted 808/Clean 808, Koto Bend/Silk Zither, Afro Marimba/Wood Block, Gritty Pulse/Velvet Hammer, Round House/Fretless Night, Trance Pluck/Square Pluck, Reed Section/Breathing Machine, Widescreen Low/Buzzing Hive.
   - `finish_14.py` is **not** for running twice on the same row: its caps on reverb, release and attack would bite again. Run it with names, only for rows just written. To redo everything: take `engine/Presets.h` of `3f1ce98`, add the new waves, then run saws, morph, rework, finish.
   - Then check with `dev/bench/rough.cpp` + `worst.py` (tuning, evenness, harshness, clicks; 1.3 is in `measured-1.3.csv`) and the engine test "every preset sounds, stays in range and fades out".
2. **Window blemishes:** the controller list's text "Roland / Cakewalk A-300PRO, A-500PRO, A-800P…" runs under its arrow; "Edit" sits slightly lower than the OSC titles. The hint for the pitch envelope must say that it always lands on the note.
3. **Tests:** write engine tests for the EQ (curve against measurement, transparent when flat), shape knobs (neutral at 0, effective), pitch envelope landing and `leaning` for old states, even note starts, reverb density, limiter, Morph level along the slider, sound maker and roles finite and levelled. Update `tests/MacPanelTest.mm` to the new layout (`tests/FakeHost.cpp` already is). Run all of them, all three skins.
4. **Guide:** every new feature for Windows and Mac, new pictures, export to `docs/`.
5. **README, CREDITS, version 1.4.0** (`CMakeLists.txt`, `vst3/Info.plist.in`, `vst3/TapparSAW_VST3.cpp`, README; About already says 1.4). CREDITS must say that short noise excerpts, partials and tone maps derived from CC0 recordings (VCSL and VSCO 2 CE by Versilian Studios) are included and list them all: `dev/recordings.txt`. `bowl` was fetched but is not used.
6. **Push without `[skip ci]`**, wait for both real builds (`bash dev/ci.sh <run id>`), package `TapparSAW-1.4-Windows.zip` (FL Studio/TapparSAW/TapparSAW_x64.dll, VST3/TapparSAW.vst3/Contents/x86_64-win/TapparSAW.vst3, guide PDF, LICENSE, CREDITS.md), send it with a short summary.

The summary must mention: reverb, limiter and oscillators are cleaner, so existing projects sound slightly different; Morph was rebuilt, so old Morph sounds change; chords or overlapping notes in mono sequences now play differently and "Last key" restores the old way; 1.3 automation of envelope times, distortion type, delay time and compressor splits maps differently; Key is pitch tracking, Velocity is how hard you play; note pan and cutoff need the FL version; A-PRO numbers come from its Live support script and can be taught; the Mac build is the GitHub Actions artifact `TapparSAW-macOS`; plugins are unsigned; presets were measured, not heard by ear.

Open for the owner, not blocking: MIT licence or closed code; the Tappara club's permission for name and colours before a public release.

## Building and testing on Linux
`cmake -S . -B build` fetches both SDKs into `third_party/`. Real builds run on GitHub (MSVC, universal Mac). Here they are cross-compiled:
```
pip install ziglang --break-system-packages;  apt install wine xvfb imagemagick gnustep-devel   # names may differ
bash dev/wintest.sh        # builds the FL and VST3 plugins into /tmp/b, runs both stand-in hosts and the validator under Wine
bash dev/fltest.sh "0 1 2" # FL stand-in host in all skins, pictures /tmp/b/n<skin>_*.png
bash dev/mactest.sh        # the Mac window through GNUstep
bash dev/ci.sh <run id>    # waits for a GitHub build; id: gh api "repos/derpmunster/TapparSAW/actions/runs?head_sha=$(git rev-parse HEAD)" --jq '.workflow_runs[0].id'
```
- `wintest.sh` builds the validator first when it is missing (`dev/buildval.sh`, half a minute). `dev/pictures/Shots.cpp` makes the guide pictures: build it like FakeHost, load a sound saved as a 4-byte length plus `Instrument::save()`, and run it on an Xvfb screen of 2400x1400 for 150 %.
- Bench: `g++ -std=c++17 -O3 -march=native -w -I. dev/bench/<name>.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread`. `rough <lane> <lanes>` prints one CSV line per preset, `rep.py` percentiles, `near <dB> <lines>` pairs that sound alike, `mlev` Morph level along its slider, `mk` the sound maker, `b` CPU, `alias`, `zip`, `rev` engine quality.
- Artifacts of GitHub builds cannot be downloaded from a cloud workspace, so the Windows zip is the cross-compiled build.
- FL pitch is relative to C5 (`kC5 = 6000`). Do not name things `near` or `far` in code that meets Windows headers.

## Measured so far
Aliasing below 12 kHz −69…−81 dB (1.3: −47…−58). Same note eight times: spread about 0.5 dB (2.1). Eight notes cost 2.2 % of a core (1.9). Morph level within ±3 dB along the slider for all 33 instruments. Sound maker 100–560 ms per sound. FL stand-in host on the new layout, skin 0: 0 failed. All stand-in tests pass with the final code (see above).

## The user's guide
Online doc: https://claude.ai/artifact/F8DWBq2i3TLoTFJFtEtNR3 (private to the owner; read and edit it with the Claude Docs tools, starting with their guide `topic.index`). Pictures are uploaded as artifact assets. Export as A4 PDF to `docs/TapparSAW Users Guide.pdf`.

To cover for 1.4: four tabs; New sound, Vary, Polish; Shape knobs; Morph slider, roles, 33 instruments, automatic setup, Strike, Grain, Body; EQ with spectrum; effect tiles (click for on/off, drag for order); compressor ranges; chords in sequences with Keys and Fit chord; LFO 2 and 3 and the filter LFO; Velocity against Key; envelopes 0 to 60 s; pitch envelope; waves: save, load, Super Saw, Invert; 12 distortions with Tone; chorus types; delay free time, filters, routing; reverb Air; phaser Pan; MIDI controllers (automatic, list, layout page, teaching, pick-up); note properties in VST hosts against FL.

## 1.5 (built 18 December 2026, branch `claude/project-thread-nd1dmq`)
Asked for by the owner while trying 1.4, all done: FX order by dragging panel titles; the Arpeggiator mode; four filters (Howl 12, Regal 24, Silk 24, Thick 24), filter drive types and six distortions (`from14()` keeps 1.4 projects' choices); own preset file format with categories, sharing as a file or a category, drop to install, preset text; the preset browser (Role, Style, Sounds like, collections, search, favourites) and the quick-menu arrow beside the name; controller knobs mapped per project (Settings > Map controller knobs, state head[3] bit 4), knobs set values at once; Morph groups Textures and Drum & Bass (13 instruments from TapparSAW's own renders); presets: FX & Risers (31), Bass > DNB (75), Plucks > Trance (75), leads with punch, Morph presets complete at Morph zero, lone super saws layered, a wide cutoff sweet spot on every preset. 661 presets + Init.
- Preset scripts of 1.5, in order: `presets_15_fx.py`, `leads_15.py`, `morph_15.py`, `saws_15.py`, `cutoff_15.py`, `dnb_15.py`, `trance_15.py`; tags `tags_15.py` (writes `engine/PresetTags.h`). Benches in `dev/bench/*15.cpp`.
- Demo reel: `python3 tools/demo_15.py <folder>` renders 12 preset demos and four one-minute songs through `tools/render_15.cpp` (-14 LUFS, limiter at -1.5 dBFS, `STEMS=<dir>` writes each track). Basses with a sub oscillator are played an octave up so the sub lands at 40-65 Hz.
- Demo reel 1.6 (a showcase, replaces the 1.5 one for marketing): `python3 tools/demo_16.py <folder> [demos trance jungle chill newwave]` renders 13 sound demos (one preset alone while cutoff, Morph, envelopes and effects move) and four produced songs through `tools/render_16.cpp`. The song file gained shaped ramps (straight, even in ratio, eased), the pitch and mod wheels as ramp targets, `vol` fader rides and `duck` side-chain dips; tracks render on all cores; the master is a 1.6:1 glue compressor, the loudness asked for per song (-11 dance, -13.5 chillout, -15 demos), a soft clip and a look-ahead limiter. `Song.lfo()` draws an LFO on any knob, `Song.val()` reads where a preset's knob stands so rides stay relative to the preset. `STEMS=<dir>` writes each track; `python3 dev/bench/mix16.py --stems <dir>/<song>` prints every track's level per 8 bars and `python3 dev/bench/mix16.py file.wav` level, brightness and band shares over time. Nobody could listen in the cloud box: the balance was set from those numbers, so the owner's ears are the real check.
- Guide pictures: `dev/pictures/Shots.cpp` with `state <file>` (4-byte length + `Instrument::save()`), run on Xvfb 2400x1400 with `<skin>,150`.
- Next asked by the owner: a standalone Windows application (TapparSAW without a DAW). Done in 1.5.1, below.

## 1.5.1: the standalone app (Windows)
`TapparSAW.exe` (`app/`): the plugins' window in a window of its own. The owner asked for it after 1.5; the plugins only changed their version.
- `app/Player.h` (no Windows code): MIDI from any thread into a queue, played at the start of each block; notes, velocity, pedal, bend, wheel and key pressure as in the VST3 version; CC 120/121/123; controller knobs through `controls::moved`; a MIDI clock sets the tempo while it runs (24 ticks a beat, a tenth of a BPM). `tests/PlayerTest.cpp` runs on every system in CI.
- `app/Standalone.cpp`: WASAPI shared mode, event driven, on its own thread with the "Pro Audio" priority (Short buffer uses IAudioClient3's shortest period, Medium 10 ms, Long 40 ms); follows the Windows default output unless one is picked, and starts again when outputs come or go. Every MIDI input is opened (checked every 2 s) unless switched off. The computer keyboard plays by key position (A W S E D F T G Y H U J K O L P and the two after; Z and X move an octave), never while an edit box has the focus. One copy at a time. The sound is kept in `%APPDATA%\TapparSAW\Standalone.state` every 10 s and on closing; settings are `App ...` values next to the plugins' in `HKCU\Software\TapparSAW`. Controller knobs are mapped from the start here, since no host has links to protect.
- The panel shows the app's items at the top of Settings through `PanelHost::standalone()`, `appMenu()`, `appPick()`, `tempo()`, `setTempo()`; Tempo is typed over the Settings button.
- Icon: `tools/app_icon.py` writes `app/TapparSAW.ico` (an orange saw wave on the Classic navy; nothing from the club's logo). `app/TapparSAW.rc` has the icon, manifest (system DPI aware) and version.
- Here: `bash dev/buildapp.sh` builds `/tmp/b/TapparSAW.exe`; `bash dev/apptest.sh` runs PlayerTest and then `tests/AppSmoke.cpp` against the exe under Wine. Wine finds an audio output only through ALSA, so the script writes `~/.asoundrc` with a null device. AppSmoke sets the window to 100 % while it runs.

## 1.6: the keyboard under the window
Asked by the owner after 1.5.1: a keyboard to play with the mouse in every version, pitch and mod wheels everywhere, a tempo selector in the app, and the mod wheel on the cutoff by default.
- `ui/Panel.cpp`: a strip `Panel::KB` (108) high under the window, shown or hidden with the Keyboard button at the end of the hint line. It is remembered as `Keyboard` (plugins, off at first) and `App keyboard` (app, on at first); `Panel::height(app)` includes it, and every open window follows when one changes it. Four octaves and a C from `Keyboard octave` (36 at first), octave buttons, softer near the back of a key, sliding plays the next key. Wheels set `Synth::setBend/setWheel` directly (atomics); the pitch wheel springs back, a double-click puts the mod wheel at zero. The app also gets a tempo box (drag, wheel, double-click or Ctrl+click to type), Tap, and a "MIDI clock" caption. Key and wheel changes redraw only their own boxes.
- Notes go through `PanelHost::playNote`: FL uses voices of its own that FL never sees (`Slot::panel`, `tidy()`); VST3 plays them on channel 16, the app on MIDI channel 15. Keys light for every note through `Instrument::light()`; `typingKeys()` shows the app's computer-keyboard range as an orange line. In FL, CC 1 now sets the mod wheel unless a mapped knob uses that number.
- Parameter `ModWheel` ("Mod Wheel Target", Cutoff or Vibrato) is the last one. Cutoff opens the filter up to four octaves (`Patch::wheelOct`). States saved before 1.6 load as Vibrato, so old projects sound as they did. Presets, preset files, pasted text and new sounds keep the player's choice. Settings has "Mod wheel" and, now in every version, "Pitch bend range".
- Tests: AppSmoke (key click, the button, tempo drag and typing), FakeHost (keys, sliding, lit keys, mod wheel, pitch wheel, partial drawing with the keyboard), Vst3Host (a key and the view size), MacPanelTest, EngineTest (the mod wheel, a 1.5 state keeps vibrato).

## NiilBongo (drum and percussion synth, in `niilbongo/`)
- **1.0.0 released 2026-12-19 from 886d68e**: zip /mnt/project-files/niilbongo/NiilBongo-1.0-Windows.zip (cross-compiled here, same files the local checks ran on; GitHub run 50433518759 green on Windows and Mac, its NiilBongo-macOS artifact is the Mac download). Not merged to main.
The companion synth, started 2026-12-19 on branch `claude/project-thread-ecg3ys`. It reuses `ui/Platform*`, `ui/MacGdi.h` and `engine/Effects.h` (the reverb) of TapparSAW; everything else is its own, namespace `nb`.
- Build and test here: `bash niilbongo/dev-build.sh fl vst app` (into /tmp/b), `bash niilbongo/dev-test.sh "0 1 2" all` (FL stand-in host per look, engine test natively and under Wine, VST3 host and Steinberg validator, app smoke test, Mac window under GNUstep).
- Kits come from `niilbongo/tools/kits.py` (writes `engine/FactoryKits.h`; levels from `tools/levels.txt`, measured by `tools/level.cpp`), grooves from `tools/grooves.py` (writes `engine/Grooves.h` and the .mid files). Demo: `tools/demo.py`.
- Append only: `enum Model`, the field lists in `engine/Kit.h`, the host parameters (0-399 master and pads, 400 Aggro, 401 FX; in VST3 401 is the kit list and FX is 402, see `vid()`/`pid()`), groove numbers (kit * 16 + place). VST3 ID `0xFDD78CC9, 0xD999436C, 0xAACBF327, 0x4BAAEF2D` never changes.
- Guide: https://claude.ai/artifact/QUoyrFLQDM8yE4xniiVEw3 , exported to `docs/NiilBongo Users Guide.pdf`.
- Names that clash with the Mac SDK and broke the Mac build: `wide`, `Pattern` (use `toWide`, `nb::Pattern` in files that include MacGdi.h); `small` is a macro in MSVC's Windows headers.
- Not checked by ear (levels and tone are set by measurement against CC0 recordings that are not shipped), and song sync was only run in the stand-in host, not in real FL Studio.

### NiilBongo 1.0.8 (2026-12-19): FX states, Metal and Bells, sound check
- **FX states** (Eetu: kits dry by default, four states each, compatible with AGGRO). `engine/Kit.h`: `FxState` (master fields MRevSize..MGlue, both sends of every pad, a loudness trim), `Kit::fxs[4]`, `Kit::fx`; `applyFx(to, keep)` stores the current knobs into the state being left (so edits persist per state) and loads the new one; `deriveFx()` makes all four from the kit's current effects (Mix = as is; used for old projects and old kit files). Saved as an "FXS1" chunk (`putFx`/`getFx`, `kFxChunk`) after the kit in kit/pack files (`saveKitAll`/`loadKitAll`) and as a state tail after "FLR1". Host parameter `kFxParam` = 401 (FL), 402 in VST3 (`vid`/`pid`; the kit program list stays 401).
- Factory: `tools/kits.py` `fxStates()` writes Room and Big per kit (`ROOM_SEND`/`BIG_SEND` by role, `BIG` per genre table) into `kFactoryFx`; `engine/Factory.h` builds them and starts every factory kit Dry. Stepping factory kits keeps the chosen state (`KitSwitch.h`). In Dry, AGGRO mellow adds no reverb send (`Drums.h`).
- Loudness: `tools/fxlevel.cpp` + `fxlevel.py --write` (writes `tools/fxtrims.txt`, read by kits.py; iterate 4 to 6 times, it is damped) match each state to Mix by K-weighted groove loudness, but a state stays quieter rather than make the limiter cut over 2 dB deeper than in Mix (Lo-fi Chill, Jungle, Hip-Hop Dry/Room end 1 to 2.5 dB quieter). AGGRO's trim is now two rows (Dry, the rest): `python3 niilbongo/tools/aggrotrim.py` (uses `tools/aggroloud.cpp`) after any kit or AGGRO change. `tools/soundcheck.cpp` takes the state as a third argument.
- UI: four buttons left of AGGRO on QUICK (`BFx`), a two-line description right of it, hint text; undo image includes `fx`. FakeHost clicks Big, Undo, Dry.
- Also in 1.0.8: Metal and Bells rebuilt (low booms, slower pressure grooves), Synthetic FM Bell and House cowbell quieter, the sound check (`tools/soundcheck.cpp`/`.py`, cumulative cuts in `tools/soundcheck.txt`, 119 pads cut). 3,709 grooves.
- Demo of every kit in all four states: scratch renderer (switches the FX param every 2 bars on the kit's first groove), file in the project's niilbongo/demo folder. Not checked by ear.

### NiilBongo after 1.0.8 (fix list, not built; Eetu: no build until he says)
- The list with status: /mnt/project-files/niilbongo/NiilBongo fix list.md (project files). Trance percussion atonal (`pluckAtonal`, `cowbellAtonal`, `stickTick` in kits.py), Trance open hat (`openHi`), every ride `up=1.9` and `rideBell()` reworked, House congas in `TRIM`.
- `tools/level.cpp` must not count the FX state trim (it did for one run: every pad dropped by its kit's Dry trim). Fixed (trims zeroed); after any relevel run the sound check `--write`, then `fxlevel` (4 rounds), then `aggrotrim.py`.
- Tonality bench (scratch): share of a pad's energy in its three strongest partials, 5-300 ms, Dry. Snares about .45, the GM Acoustic side stick .3.
- Percussion kits as an accompaniment (notes 6 and 7): recipes `eggShaker`, `cabasa`, `caxixi`, `shekere`, `handBass/handTone/handSlap`, `stickDrum`, `woodClack`, `templeBlock`, `guiroLong` in kits.py. Shakers centre 3.8-4.9 kHz with under 8 % above 10 kHz (drum kit hats 7-9 kHz, 10-26 %). New pads appended at free indices (Latin 28-30, Afro 24-31, Middle Eastern 23-29, Indian 24-29, Orchestral 25-29, Foley 24-26); some pads renamed in place (Latin 23 Tamborim, 24 Egg Shaker, 26 Caxixi, 27 Guiro Long; Afro 20 Egg Shaker, 23 Caxixi; ME 20, Indian 22 Egg Shaker; Synthetic 20/21 Synth Shaker/Cabasa).
- Afro, Middle Eastern, Indian grooves (kits 13-15, slots 0-11) all rewritten in grooves.py: no bells, jingles or cymbals (checked by script), accents only on the low pulse, slow grooves with a sixteenth shaker. `SHAKERS` per kit: percussion Fill variations play on the busiest non-shaker part (`lead`), gentler in 13-15. Middle Eastern: Darbuka Doum -3 dB and kit volume +3 dB (the doum filled the limiter). 3,915 grooves.
- Note 8 (Eetu: not dynamic enough): kits 13-15 slots 0-11 rewritten again as 64-step phrases. grooves.py helpers `ph()` (bars of 16), `L(line, map)` (one drum's strokes as letters, e.g. `DAR` darbuka D/T/K with case for loudness, R/Q a tek roll; `TAB` tabla bols, Dha = Na + Ge), `M()` (merge). `ONE_HAND` + `one_hand()` keep a drum to one stroke a step in the variations. variants2 fallbacks (Sparse keeps a shaker's eighths, Syncopated pushes the lowest drum when the lowest pad is a shaker) so no 1.0.8 groove number disappears: check new Grooves.h against `git show 8a6ef15:niilbongo/engine/Grooves.h` after any groove change. 3,935 grooves.
- FakeHost redraw check parks the real cursor off the window first (on the GitHub Windows runner it sat over the window once the TapparSAW tests stopped running there, and the resize's mouse move drew a hover).
- Sound check note: the percussion reference is the median of bank A's drums; making a kit's riq/jingle pads quieter moves it, and other pads then get cut (Middle Eastern Bendir, Naqqara, Hand Clap). Excluding hats from the reference made it worse (shakers are loud to the ear), so it stays.
- Scratch groove renderer used for the demo: render `d->setGroove(n); grooveOn` per groove in Dry (like fxlevel.cpp), old build from a worktree of the previous commit.
- Builds: the repository is public (23:18 UTC 12-19), GitHub Actions are free again, so pushes go without `[skip ci]`; the build workflow's NiilBongo-macOS.zip is the Mac release (a separate zip next to the Windows one, Eetu 23:19). Artifacts cannot be downloaded from this environment (blob host blocked).

### NiilBongo 1.0.7 (2026-12-19): listening fixes
Eetu went through the kits by ear (about 45 notes in half an hour). All of them are marked `1.0.7` in `tools/kits.py` and `tools/grooves.py`.
- **Levels:** `kits.py` has `TRIM` (kit, pad: dB on top of the role's level), `NAME_TRIM` (by pad name, every kit) and `trimOf()`, which also turns down every high ringing bell/bar/plate/fm sound (tune 1200 Hz up, decay .3 s up) that has no trim of its own: the loudness bench hears those as quieter than he does. `python3 niilbongo/tools/kits.py -v` lists the automatic ones.
- **Rides:** `ride()` raises every ride (`up=1.2`) and adds an `air()` layer; Jungle sets its own.
- **Roll rows:** in `grooves.py` a row keyed `ROLL(pad)` (pad + 100) plays two thirty-second notes a step; `readGroove` decodes it (`pad >= 100`). Used for the trap and drill snare rolls and the orchestral snare rolls.
- **Flair:** variations, hits and part pauses leave drum kicks and the backbeat alone (`applyFlair`).
- Orchestral: 25 pads now (Castanets Flair is a stack of clicks with growing attack times: a rattle, not separate hits; a real one would need a per-layer start delay in the engine). 3,710 grooves. AGGRO trim table re-measured.
- Open: Eetu's "notes are still on C0 in FL" (could not reproduce, asked where he sees it).

### NiilBongo 1.0.6 (2026-12-19): speed
- Engine: `FlushDenormals` in `Drums::render` (fading tails made some kits 3 times slower, worst while idle); the reverb rests once its input and tail are below -120 dB for a quarter second (`verbQuiet`), and the whole master chain rests after half a second of silence with no pad alive (`asleep`). Bench (scratch, 23 kits, own groove, 44.1 kHz): mean 1.79% of a core to 1.25%, idle about 0.6% (up to 3.4%) to about zero.
- Window: the wall, rink and band are drawn once into a Bitmap (`back`, Windows only; rebuilt on look or size change) and copied back under each change; `tidyDamage()` merges many small changes into one box or a whole redraw; a change inside the page fills only its own patch; tabs hurt only the page; a clicked pad lights at once; `knob()` updates `seenValue` so the timer does not draw a knob twice. Under Wine: a one-box redraw 17-20 ms to about 5 ms, a 32-box redraw 108 ms to 21 ms. Real Windows is faster in absolute terms; not measured there.
- FakeHost checks that partial redraws give exactly the picture a whole redraw gives (pads, knob drag and hover, tabs). To time paints again: wrap `onPaint` with QueryPerformanceCounter and log to a file (env vars do not pass through dev/w.sh).

### NiilBongo 1.0.5 (2026-12-19): Flair
- Eetu's "flair" tool: fills, variations, hits and pauses on any groove, each with how often (off, every 1/2/4/8 bars), how long (2/4/8/16 sixteenths), where (start, middle, end of the bar) and amount. `Flair`/`applyFlair` in engine/Groove.h: the groove is laid out over eight bars (128 steps) before Speed is applied; seeded, so the same roll gives the same groove; "Roll again" takes a new seed. `Drums::flair`, regenerated in `setGroove` with a mask of the pads the kit has. Saved in a state tail "FLR1" (76 bytes after "GRC1").
- UI: fifth tab FLAIR (tabs are now 70 wide, 72 apart), 16 click-to-cycle boxes (right-click goes back), Flair on, Roll again. Not automatable on purpose (no new host parameters).
- Fill pads assume the drum kits' layout (snare 2, toms 14 11 9 7 5, crash 13) when the groove belongs to a drum kit; otherwise the pads the groove plays.
- Not checked by ear. Ideas left: a Flair amount per song section, user-drawn fills.

### NiilBongo 1.0.4 (2026-12-19, overnight review)
- Groove Speed, Swing and Feel (engine/Groove.h `readGroove(number, p, speed, swing, feel)`, `kAsWritten` = 99; Drums `gSpeed/gSwing/gFeel`, `shapeGroove`): three submenus at the top of the groove menu, no new knobs. Saved in a new state tail "GRC1" (16 bytes after "AGR1"); older projects load as written (tested).
- Timing: the limiter always delays the main pair by its look-ahead (on or off), the other outputs wait the same (`late[]` in Drums::block), and the hosts are told (FL `FHD_SetLatency`, VST3 `getLatencySamples` + `kLatencyChanged`). `renderPad` cuts the latency off the head of a WAV. NOT checked in real FL: that FL compensates a generator's latency as expected.
- Benches kept as scratch only: every factory pad rendered (peak, tail, DC, balance: nothing to fix); CPU at 22-192 kHz and blocks of 1-2048 (stable, about 7% of a core at 44.1 kHz under a heavy stress pattern, one hit under 10% of a 64-sample block).
- CI of 250678c failed on Windows in TapparSAW's own EngineTest "multicore is faster" (a timing check, nothing of NiilBongo's); the next run (2909d25) is the one to look at.

### NiilBongo 1.0.3 (2026-12-19)
- Library (engine/KitFile.h): categories are folders in Documents/NiilBongo/Kits; a category travels as one pack file ("NBPACK1", same
  .niilbongo extension, written to Documents/NiilBongo/Shared); a pad's sound is a .niilpad file in Documents/NiilBongo/Sounds, which is a kit
  whose first pad is the sound (so it is versioned as kits are), as text "NIILPAD:". DrumPanel::openFile takes all three from a drop or the menu.
- Look: DrumPanel::rink() draws the ice under the pads (plain rink markings), sticker shapes 5 (puck) and 6 (crest patch, a plain shield),
  AGGRO as a puck on a face-off spot with a goal light, the meter as scoreboard lamps, crossed sticks beside the name. Original art only.
- Undo/Redo: DrumPanel::watchUndo() looks at the kit five times a second and makes a step once it has stood still; nothing in the engine.
- KitSwitch.h: notes and outputs stay when another kit comes in, once the kit in use has been routed. Main menu: Pad notes (C5 or General
  MIDI 36), Export every pad as a WAV file.
- The window now follows parameters the host moves (seenValue in onTimer).
- Cymbals: a spectrum bench (render hats/crash/ride of every drum kit, centroid and band shares) showed 1.0.2 had hardly moved them; now
  hats peak near 8 kHz. Numbers in the comment at hatAcoustic() in tools/kits.py.

### NiilBongo 1.0.2 (2026-12-19)
Eetu's notes on 1.0.1, all in: hats, crashes, rides and ride bells tuned higher in every kit (kits.py: hat() x1.35, hatAcoustic body x1.12,
cymbal() x4.4 capped 2300 with a splash noise layer, ride 1550 to 1900); Techno drier; Trance hats punchier; AGGRO stronger both ways with a
loudness trim table in Drums.h (re-measure with a copy of the scratch tool described there whenever AGGRO or the kits change: mean loudness of
every kit's first groove at AGGRO 0 to 1 must stay within 0.5 dB); the AGGRO knob turns red towards full and light blue towards mellow.
Grooves: 3,701 (was 712). grooves.py has three layers: the hand-written grooves (16 places a kit, the last ones after famous drum parts,
named for the style, never a song or artist), the 1.0.1 family (4096 + groove * 8 + place) and the 1.0.2 family (16384 + groove * 16 + place:
Tight, Loose, Ghost notes, Sparse, Open hats, Ride, Syncopated, Accents). FEEL overrides a groove's feel (Tight 0, Loose 1 to 1.6).
tools/midifiles.cpp writes the MIDI files of the download with the engine's own writer, so they carry the feel.
Open: a host's change of AGGRO did not repaint the knob in the FL stand-in (dragging does): check automation repaint.

### NiilBongo 1.0.1 (2026-12-19, commit 21ce684)
- 23 kits: GM Acoustic (20), Jazz (21), Metal (22) appended so no kit or groove number moves; `engine/KitSwitch.h` gives the menu order (drum kits, then percussion) for the arrows, FL presets (FHD_SetNumPresets, FPN_Preset, FPD_SetPreset), MIDI program change (FL MIDIIn, app) and the VST3 program list (ParamID kNumParams + 1).
- AGGRO: `Kit::aggro` (.5 = as made), host parameter 400 (`kAggroParam`), saved in the project state as an "AGR1" tail after "GRV1", not in kit files. `Drums::aggroSound` + master section in `Drums::block`.
- Held notes: `Voice::release()` fades a long sound sooner when its note ends; FL voices now live until FL's Voice_Release; grooves hold `GrooveHit::len` sixteenths.
- Grooves: families (4096 + groove * 8 + place), `feel` per groove (grooves.py `KIT_FEEL`), triplet swing = swing -1/3. 712 grooves.
- Window: QUICK tab (OfEvery moves every layer; OfAggro the big knob), tabs 84 px wide.
