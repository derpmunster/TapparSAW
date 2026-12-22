# TapparSAW

A free synth for FL Studio and VST3: big super saws, modelled pianos, brass and strings, and real instruments in Morph.

TapparSAW is a free synthesizer for FL Studio and VST3 hosts on Windows and Mac, and on Windows also a standalone app. It started as a super saw synth and grew into a full instrument: three oscillators with super saw stacks, modelled pianos, electric pianos, guitars, brass, strings and woodwinds, Morph, which turns any sound into an instrument made from real recordings, vowel filters and voices, a sequencer with 1,800 written phrases, built-in effects and 1,263 presets.

- Super saw stacks on all three oscillators, sub and noise
- Five tabs: Presets, Synth, Sequencer, Morph and FX
- New sound, Vary and Polish: a finished, levelled sound in one click, and eight Shape knobs
- Drawable waveforms with a harmonics editor, saved and loaded as WAV
- Nineteen filters in five characters, four filter drive types, key tracking, velocity and a choice of LFO
- Morph: one slider from the synth to 54 built-in instruments, or to your own WAV, MP3 or recording
- Three oscillators with stereo separation and unison: 1 to 16 voices, four spacings, chord stacks, phase lock, voice drift
- Seven effects in any order: eighteen distortions and four guitar amps, phaser, chorus types, delay with filters, reverb, an EQ with a live spectrum and a three-band compressor
- Sequencer with patterns of 1 to 16 steps, an arpeggiator and chords in mono patterns
- Axechops: 1,800 written bass, chord, lead and arp phrases (Trance, House, Hip-Hop, Jazzy, and since 1.12 Rock riffs for the electric guitar, Acoustic sequences for the acoustic guitar and the pianos, and an Electronic mix) that play from the key you hold in time with the song, in any key and scale, with Flair for fills and variations, and the Rock and Acoustic phrases played as guitar performances on the guitars (voicings, strum direction and stagger, palm mutes, fingerpicking, and 170 solos written note by note); save as MIDI or put into FL Studio's piano roll
- Real instruments in place of Osc 1: 32 modelled pianos, electric pianos, guitars from nylon to jazz box, harp, brass, bowed strings and woodwinds, each with six knobs, and drop D and DADGAD tunings for the six-string guitars
- Vowel filters, vowel waves and Morph voices for choirs and talking sounds
- 1,263 presets in eight categories with a browser (role, style, sounds like, search, favourites), your own categories, and sharing as one file or a short text
- A keyboard under the window for the mouse, with pitch and mod wheels; the mod wheel opens the filter or adds vibrato
- Undo for everything
- Mono, legato and poly modes, three LFOs, envelopes up to 60 seconds, per-note expression in VST3
- MIDI controllers found automatically, mapped per project when you choose, with a page that shows and teaches every knob
- Classic, Dark and Light looks
- Voices spread over several processor cores

The FL Studio version adds slide notes, and per-note pitch, pan, Mod X and Mod Y from the piano roll.

The standalone app (`TapparSAW.exe`, Windows) plays without a DAW: from any MIDI keyboard or the computer keyboard, through Windows audio, with a tempo box and Tap button or a MIDI clock. It opens with the sound you played last.

The user's guide for Windows and Mac is `docs/TapparSAW Users Guide.pdf`.

## Layout

| Folder | What |
| --- | --- |
| `engine/` | All sound code. No plugin-format types |
| `ui/` | The window: shared code plus a thin layer for each system |
| `fl/`, `vst3/` | Thin wrappers for each format |
| `app/` | The standalone app for Windows: audio, MIDI and the computer keyboard around the same window |
| `tests/` | Engine measurements and small test hosts |
| `tools/` | The scripts that made the presets and Morph instruments |
| `dev/`, `docs/` | Working notes and build scripts, and the user's guide |

## Build

Every push to GitHub builds both systems (`.github/workflows/build.yml`). Download the results from the run's page.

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
