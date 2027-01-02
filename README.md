# TapparSAW

A free synth for FL Studio and VST3: big super saws, acid and gritty synths, modeled pianos and guitars, and real instruments in Morph.

TapparSAW is a free synthesizer for FL Studio and VST3 hosts on Windows and Mac, and on Windows also a standalone app. It started as a super saw synth and grew into a full instrument: three oscillators with super saw stacks, modeled pianos, electric pianos, an organ, guitars and basses, Morph, which turns any sound into an instrument made from real recordings, vowel filters and voices, a sequencer with 1,800 written phrases and 104 licks, riffs and piano parts, built-in effects and 1,775 presets.

- Super saw stacks on all three oscillators, sub and noise
- Five tabs: Browser, Synth, Sequencer, Morph and FX
- New sound, Vary and Polish: a finished, leveled sound in one click, and eight Shape knobs
- Drawable waveforms with a harmonics editor, saved and loaded as WAV
- Twenty filters, among them the squelch of acid house with its accents and slides, four filter drive types, key tracking, velocity and a choice of LFO
- Morph: one slider from the synth to 57 built-in sounds, or to your own WAV, MP3 or recording
- Three oscillators with stereo separation and unison: 1 to 16 voices, four spacings, chord stacks, phase lock, voice drift
- Seven effects in any order: nineteen distortions and four guitar amps, with grit that can open and close with the filter, phaser, chorus types, delay with filters, reverb, an EQ with a live spectrum and a three-band compressor
- Sequencer with patterns of 1 to 16 steps, an arpeggiator, chords in mono patterns, Fill, which changes the last two beats of every 2nd, 4th or 8th bar, and New line, which writes a line into the steps
- Axechops: 1,800 written bass, chord, lead and arp phrases (Trance, House, Hip-Hop, Jazzy, and since 1.12 Rock riffs for the electric guitar, Acoustic sequences for the acoustic guitar and the pianos, and an Electronic mix) that play from the key you hold in time with the song, in any key and scale, with Flair for fills and variations, and the Rock and Acoustic phrases played as guitar performances on the guitars (voicings, strum direction and stagger, palm mutes, fingerpicking, and 170 solos written note by note); save as MIDI or put into FL Studio's piano roll
- Licks: 96 licks and riffs for guitars and basses, from funk to metal, and eight piano parts for two hands. One held key plays one, a chord leads it, and Variance sets how much the player changes from one time round to the next. 83 presets open with their own
- Low end: a clean sub under any sound that adds only what the sound is missing, set for every bass preset
- Real instruments in place of Osc 1: 26 modeled pianos, electric pianos, an organ with drawbars, a clav, an electric sitar, guitars from nylon to jazz box, a bass guitar, a harp and an FM bass and bell, each with six knobs, drop D and DADGAD tunings for the six-string guitars and four microphone places for the acoustic pianos
- Vowel filters, vowel waves and Morph voices for choirs and talking sounds
- 1,775 presets in eight categories with a browser (role, style, sounds like, search, favorites), your own categories, and sharing as one file or a short text
- A keyboard under the window for the mouse, with pitch and mod wheels; the mod wheel opens the filter or adds vibrato
- Undo for everything
- Mono, legato and poly modes, three LFOs that can follow the song or rise once and land on the bar, a vibrato that comes in late, a pump on the finished sound, envelopes up to 60 seconds, per-note expression and MPE controllers in the VST3
- MIDI controllers found automatically, mapped per project when you choose, with a page that shows and teaches every knob
- Classic, Dark and Light looks
- Voices spread over several processor cores

The FL Studio version adds slide notes, and per-note pitch, pan, Mod X and Mod Y from the piano roll.

The standalone app (`TapparSAW.exe`, Windows) plays without a DAW: from any MIDI keyboard or the computer keyboard, through Windows audio, with a tempo box and Tap button or a MIDI clock. It opens with the sound you played last.

The user's guide for Windows and Mac is `docs/TapparSAW Users Guide.pdf`.

## Install

Take the file for your system from [eetusalin.fi/projects/tapparsaw](https://eetusalin.fi/projects/tapparsaw/) and open it.

| System | File |
| --- | --- |
| Windows 10 or 11, 64-bit | `TapparSAW-<version>-Windows-Setup.exe` |
| macOS 10.15 or later, Intel or Apple Silicon | `TapparSAW-<version>-Mac.pkg` |

The installer puts TapparSAW into every FL Studio it finds and adds the VST3 plugin, on Windows also the standalone app. It replaces an older version, and your own presets and settings stay. Afterward choose Options > Manage plugins > Find installed plugins in FL Studio.

TapparSAW isn't registered with Microsoft or Apple, so both systems warn when you open it. On Windows click More info, then Run anyway. On a Mac open System Settings > Privacy & Security and click Open Anyway.

On a Mac, an update of FL Studio takes added plugins away. `Add to FL Studio` in `/Library/Application Support/TapparSAW` puts TapparSAW back.

To remove it, use Settings > Apps on Windows, and `Uninstall TapparSAW` in the same folder on a Mac.

The two zips in a release hold the same files, for copying in by hand. The user's guide says where they go.

## Layout

| Folder | What |
| --- | --- |
| `engine/` | All sound code. No plugin-format types |
| `ui/` | The window: shared code plus a thin layer for each system |
| `fl/`, `vst3/` | Thin wrappers for each format |
| `app/` | The standalone app for Windows: audio, MIDI and the computer keyboard around the same window |
| `installer/` | The Windows and Mac installers with their tests |
| `tests/` | Engine measurements and small test hosts |
| `tools/` | The scripts that made the presets and Morph instruments |
| `dev/`, `docs/` | Documentation for whoever works on the code (start with `CLAUDE.md`), build scripts and benches, and the user's guide |

## Build

Every push to GitHub builds both systems, makes the zips and the installers, and tests them (`.github/workflows/build.yml`), unless its message has `[skip ci]`. Download the results from the run's page.

Windows needs Visual Studio 2022 (C++ tools), CMake and git:

    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release

macOS needs Xcode and CMake:

    cmake -S . -B build "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
    cmake --build build
    ctest --test-dir build

The plugins and the app land in `build/out`. The FL Studio and VST3 SDKs are downloaded on the first run.

MIT licensed, see `LICENSE` and `CREDITS.md`. This project is not affiliated with or endorsed by Tappara, Image-Line or Steinberg.
