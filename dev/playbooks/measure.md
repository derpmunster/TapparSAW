# Measure: same sound, load, levels

Read this after a change to `engine/`, or to answer "is it heavier", "is it louder", "does it still sound the same".

## Does an older project sound the same?

```sh
bash dev/old.sh v1.25.0                # every preset as a project of that version, sample by sample; ends "== <n> the same to the sample, 0 not"
WILD=1 bash dev/old.sh v1.25.0         # the same under a careless player: overlaps, bend, wheel, pedal, automation. The number is the seed
LIST=1 bash dev/old.sh v1.25.0         # presets picked anew from each version's own list: what differs by more than .3 dB
bash dev/old.sh v1.25.0 "Night Drive"  # one preset
```

One to two and a half minutes on four cores, no Wine. It keeps the old engine in `/tmp/old/<tag>`. Tags go back to v1.10.2; get them with `git fetch --tags`. Against versions before 1.16 guitars, basses and acoustic pianos differ on purpose; with `WILD` add `KINDS=511` there.

A difference in the last bits only: the order of operations in a loop has changed. Put it back.

## Load

`bash dev/speed.sh v1.25.0` plays every eighth preset with both engines in turn and says how much of a core a chord takes: 1.4 to 1.5 % in 1.23 and 1.24. Compare only figures of one run, on a quiet machine; earlier ones came from others.

- The worst single block, which is what crackles: `dev/bench/peaks117.cpp`.
- Helper threads work only when a sound would need more than 6 % of a core (`perNote` in `engine/Synth.h`); below that, waking them costs more than they save. The benches switch them off.
- What made it lighter in 1.17, for whoever changes a loop: notes go through the filter four side by side, partials and echoes eight at a time (`F8`), four values enter a vector by `F4::of()`, powers and exponentials are worked out only when their knob moved, and knobs are looked at only after a turn.

## Benches

`dev/bench/*.cpp` build from the root; many have their line at the top:

```sh
g++ -std=c++17 -O2 -w -I. dev/bench/keys117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/keys117
```

| Question | Bench |
| --- | --- |
| How loud is each preset against its kind? | `volumes122`, then `tools/volumes_122.py` (without `--write` it only says) |
| Limiter, Cutoff's range, faults, likeness, keys | the table in [presets.md](presets.md#new-or-changed-sounds) |
| The same at 44.1, 96 and 192 kHz? | `rates117` |
| The same at other block sizes? | `line117` |
| False tones | `alias117`, for Cross `cross123`, wavetables `tables124` |
| Clicks between presets | `click123` (Play on click), `opens121` |
| An instrument against recordings | `guitar_cmp.py`, `piano_cmp.py`, `realguitar.py` |

The number in a name is the version it was written for; all but two old ones compile today (`dev/toolcheck.sh`). Recordings for comparison are listed in `dev/recordings.txt`, are fetched, and never go into the repository.
