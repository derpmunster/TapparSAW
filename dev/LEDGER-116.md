# The 1.16 run: guitars and basses, then acoustic pianos

The owner tested 1.15.0 on 2026-12-23 and asked for two runs ("Run the guitar and bass prompt first, when done, acoustic pianos",
02:06 UTC). The prompts are his Claude Docs, with copies in the project files (tapparsaw-1.16/). This file is the run's memory: what
was measured, what was tried, what was kept and why. No release is built before he says so.

## The bench

`dev/bench/guitars116.cpp` plays every guitar and bass preset and measures it, `guitars116.py` runs it on four cores and holds the
ten checks (`guitars116_check.py`) and the listening program (`guitars116_hear.py`, YAMNet).

```
python3 dev/bench/guitars116.py build                                              # /tmp/g116
python3 dev/bench/guitars116.py rows /tmp/t.tsv --wav /tmp/w                       # all 210, about two minutes; --only Bass, --names "A,B" for some
python3 dev/bench/guitars116.py hears /tmp/w /tmp/h.json /tmp/t.tsv
python3 dev/bench/guitars116.py check /tmp/t.tsv dev/run-116/before.tsv --heard /tmp/h.json --heardbefore dev/run-116/before-heard.json
/tmp/g116 range ; /tmp/g116 low "Fingered Electric Bass"
```

Recordings (measuring only, nothing of them ships): IDMT-SMT-Bass and its single tracks, a precision bass, GuitarSet, the raw guitar
signals of 1.14. Real players on the listening program: all 17 bass lines are "Bass guitar" at .32 to .66, 43 of 48 acoustic takes are
a guitar first of all instruments, median .17.

## Step 0: 1.15.0 (736a95d), `dev/run-116/before.tsv`

None of the 210 presets passes all ten checks. How many fail each:

| Check | All 210 | 18 basses | 48 patterned |
| --- | --- | --- | --- |
| Stops when let go | 108 | 14 | 16 |
| Low end | 19 | 18 | 1 |
| Squeaks and buzz | 186 | 13 | 43 |
| Room (left a second later) | 104 | 14 | 19 |
| Loudness against neighbours | 97 | 8 | 30 |
| Soft to hard | 84 | 12 | 10 |
| The same note twice | 181 | 18 | 45 |
| Plays its brief | 48 | - | 48 |
| Heard as itself | 85 | 16 | 26 |

Phrases against the instruments' ranges (1,800 phrases, 12 keys, 787,764 notes an instrument): lowest note E0 on a guitar and E-1 on a
bass; under the lowest string 32,562 notes on every six-string and bass (all 284 plain bass phrases), 77,312 on the baritone, 217,273 on
the ukulele, 150,059 on the mandolin, 101,770 on the banjo; over the neck 99,378 on a bass.

Found on the way: in the sequencer and the arpeggiator every stroke of a voice is struck with the same random numbers, because nothing
moves the voice's dice on between two steps. All the variation the engine has (loudness, brightness, fades, the pick's place) is rolled
once and repeated: a good part of "Morse code". Mandolin Tremolo is heard as a car horn, Banjo Roll as a ring tone, Flamenco Rasgueado as
a synthesizer.
