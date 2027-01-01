# The 1.13 guitar run: the ledger

**History, never required reading.** The guitar run of 1.13. Its rules that still hold are in `dev/playbooks/instruments.md`; topics by cycle in `dev/INDEX.md`. Paths under `/tmp` are gone.

The run's memory (the prompt: "TapparSAW 1.13 prompt: guitars, the long run", 2026-12-21). Every cycle reads this first and appends
to it. Numbers come from the benches below; nothing here is a listening impression.

## How to measure

- Performances: `g++ -std=c++17 -O2 -w -I. tools/perfmeas_113.cpp -o /tmp/perfmeas && /tmp/perfmeas [phrases.csv]` (per style and role, means over the phrases; the CSV has every phrase).
- The probe set: `tools/probe_113.cpp` renders it (`/tmp/probe <dir> all`), `python3 tools/probe_113.py <dir> [<baseline dir>]` measures it and prints the change against the baseline.
- Against the recordings: `python3 dev/bench/guitar_cmp.py /tmp/gref/<instrument> "<model>"` (score, lower is closer; `/tmp/models` built from `dev/bench/models.cpp`; `guitar_cmp.py fetch /tmp/gref` gets the recordings).
- CPU: `/tmp/models cpu "<model>"` (16 notes held, share of one core). Presets at full velocity: `dev/bench/gpeaks.cpp` (every Guitars row, E2 E3 E4 at v 1, the peak against the 1.5 ceiling).
- Tests: `EngineTest` (quick checks in CLAUDE.md) and `bash dev/mactest.sh`, both at 0 failed before a push.

Tolerances for a guarded number: a bench score worse by 0.3, a probe peak above 1.45 where it was under, CPU up more than 10 %,
a performance count leaving its target band. The 1.5 ceiling is the synth's own soft hold (`Synth::hold`): a peak that reads 1.50 means
the hold was working, not that the wave clipped.

## Baseline: 1.12.0 (commit 6a9bc38)

### Sounds

Scores against the recordings (partials, attack, noise, brightness; lower is closer):

| Model | Score | Partials | Attack | Noise | Brightness |
| --- | --- | --- | --- | --- | --- |
| Nylon Guitar | 20.77 | 9.8 | 11.5 | 4.9 | 7.5 |
| Steel Guitar | 18.02 | 8.2 | 8.2 | 4.5 | 8.7 |
| Single Coil Guitar | 20.26 | 9.8 | 9.6 | 7.1 | 7.0 |
| Jazz Guitar | 16.31 | 8.7 | 8.2 | 5.4 | 3.8 |
| Banjo | 19.81 | 8.2 | 7.9 | 10.3 | 9.2 |

CPU, 16 notes held, share of one core (bare model, no effects):

```
Nylon Guitar     7.2 % of a core with 16 notes
Steel Guitar     7.7 % of a core with 16 notes
Parlour Guitar   7.7 % of a core with 16 notes
Twelve-String   11.6 % of a core with 16 notes
Single Coil Guitar   7.8 % of a core with 16 notes
Humbucker Guitar   7.6 % of a core with 16 notes
Jazz Guitar      7.6 % of a core with 16 notes
Ukulele          6.7 % of a core with 16 notes
Mandolin        11.1 % of a core with 16 notes
Banjo            6.4 % of a core with 16 notes
```

Guitars presets at full velocity (E2 E3 E4 together): 54 of 200 reach the 1.5 ceiling, mean peak 1.15, mean RMS -18.4 dB (`/tmp/gpeaks0.txt`).

The probe set (`/tmp/probe0`): single notes E4 at v .3 .6 .9 (attack to 90 %, centroid over 60 to 260 ms, halo = energy between the
partials under the partials at .15-.4, .4-.8, .8-1.6 s, the level at .8-1.0 s against .1-.3 s), chords (an open E, the ring .1-.5 s
and .5-1 s after the strings are let go, under the held level), parts (each style and role alone, 8 bars):

```
c_Campfire_Strum             held   -36.8 dB  ring   -20.0 dB  late   -29.5 dB  peak     1.1
c_Crunch_Rhythm              held   -27.6 dB  ring   -23.2 dB  late   -32.6 dB  peak     0.5
c_Humbucker_Clean            held   -29.0 dB  ring   -23.7 dB  late   -33.2 dB  peak     1.0
c_Jazz_Box_Ballad            held   -25.3 dB  ring   -17.5 dB  late   -24.3 dB  peak     0.9
c_Nylon_Guitar               held   -33.9 dB  ring   -27.3 dB  late   -42.1 dB  peak     1.2
c_Steel_Guitar               held   -35.3 dB  ring   -20.9 dB  late   -30.4 dB  peak     1.1
n_Humbucker_Clean_3          attack     6.7 ms  centroid  1268.1 Hz  halo   -46.2   -32.3   -15.5 dB  late    -9.3 dB  peak     0.1
n_Humbucker_Clean_6          attack     6.6 ms  centroid  1449.5 Hz  halo   -45.9   -32.4   -15.4 dB  late    -9.4 dB  peak     0.3
n_Humbucker_Clean_9          attack     6.5 ms  centroid  1574.5 Hz  halo   -45.9   -32.1   -15.2 dB  late    -9.7 dB  peak     0.4
n_Nylon_Guitar_3             attack    20.9 ms  centroid   774.5 Hz  halo   -37.8   -28.0   -11.4 dB  late   -12.7 dB  peak     0.3
n_Nylon_Guitar_6             attack    15.5 ms  centroid   853.9 Hz  halo   -37.0   -28.9   -12.2 dB  late   -12.9 dB  peak     0.6
n_Nylon_Guitar_9             attack    12.4 ms  centroid   934.2 Hz  halo   -37.1   -29.8   -12.9 dB  late   -12.9 dB  peak     0.9
n_Overdriven_Lead_3          attack     6.3 ms  centroid  1761.2 Hz  halo   -24.0   -28.7   -15.3 dB  late    -5.5 dB  peak     0.3
n_Overdriven_Lead_6          attack     4.9 ms  centroid  2008.6 Hz  halo   -22.6   -23.6   -15.3 dB  late    -3.3 dB  peak     0.3
n_Overdriven_Lead_9          attack     4.8 ms  centroid  2092.1 Hz  halo   -25.5   -23.7   -15.5 dB  late    -2.2 dB  peak     0.3
n_Steel_Guitar_3             attack    10.8 ms  centroid  1227.2 Hz  halo   -29.5   -29.2   -16.4 dB  late   -15.7 dB  peak     0.3
n_Steel_Guitar_6             attack    10.7 ms  centroid  1602.1 Hz  halo   -30.6   -29.8   -17.1 dB  late   -15.7 dB  peak     0.6
n_Steel_Guitar_9             attack    10.6 ms  centroid  1964.0 Hz  halo   -30.3   -29.7   -16.8 dB  late   -15.7 dB  peak     0.9
p_Ambient_Arp                rms   -22.3 dB  peak     1.2  crest    23.7 dB  bar swing     2.1 dB  last-first     0.6 dB
p_Ambient_Bass               rms   -33.8 dB  peak     0.3  crest    24.4 dB  bar swing    20.9 dB  last-first   -20.7 dB
p_Ambient_Chords             rms   -34.0 dB  peak     0.5  crest    28.4 dB  bar swing     8.7 dB  last-first    -3.1 dB
p_Ambient_Lead               rms   -30.0 dB  peak     0.5  crest    24.7 dB  bar swing     1.8 dB  last-first     0.2 dB
p_Blues_Arp                  rms   -21.1 dB  peak     1.1  crest    22.1 dB  bar swing     0.7 dB  last-first     0.1 dB
p_Blues_Bass                 rms   -24.1 dB  peak     0.5  crest    17.7 dB  bar swing     0.7 dB  last-first    -0.5 dB
p_Blues_Chords               rms   -19.8 dB  peak     1.5  crest    23.1 dB  bar swing     1.0 dB  last-first    -0.8 dB
p_Blues_Lead                 rms   -29.5 dB  peak     0.4  crest    21.5 dB  bar swing     3.3 dB  last-first    -2.8 dB
p_Country_Arp                rms   -23.6 dB  peak     1.0  crest    23.8 dB  bar swing     4.7 dB  last-first    -4.0 dB
p_Country_Bass               rms   -22.4 dB  peak     0.6  crest    18.5 dB  bar swing     2.6 dB  last-first    -1.0 dB
p_Country_Chords             rms   -19.9 dB  peak     1.4  crest    22.6 dB  bar swing     1.5 dB  last-first    -1.0 dB
p_Country_Lead               rms   -33.1 dB  peak     0.5  crest    26.5 dB  bar swing     6.0 dB  last-first    -5.2 dB
p_Hard_rock_Arp              rms   -28.0 dB  peak     0.8  crest    26.5 dB  bar swing     8.9 dB  last-first     7.1 dB
p_Hard_rock_Bass             rms   -25.4 dB  peak     0.8  crest    23.7 dB  bar swing     2.7 dB  last-first    -0.7 dB
p_Hard_rock_Chords           rms   -24.1 dB  peak     0.5  crest    17.6 dB  bar swing     3.6 dB  last-first     1.3 dB
p_Hard_rock_Lead             rms   -26.9 dB  peak     0.4  crest    18.0 dB  bar swing     2.7 dB  last-first     2.0 dB
p_Heavy_metal_Arp            rms   -21.0 dB  peak     0.9  crest    20.3 dB  bar swing     0.2 dB  last-first    -0.0 dB
p_Heavy_metal_Bass           rms   -22.7 dB  peak     0.6  crest    18.7 dB  bar swing     0.4 dB  last-first     0.0 dB
p_Heavy_metal_Chords         rms   -21.8 dB  peak     0.7  crest    19.3 dB  bar swing     0.2 dB  last-first     0.1 dB
p_Heavy_metal_Lead           rms   -26.6 dB  peak     0.3  crest    17.5 dB  bar swing     0.4 dB  last-first     0.1 dB
p_House_Arp                  rms   -29.0 dB  peak     0.8  crest    27.3 dB  bar swing     5.5 dB  last-first    -1.5 dB
p_House_Bass                 rms   -23.6 dB  peak     0.5  crest    17.2 dB  bar swing     1.3 dB  last-first    -0.7 dB
p_House_Chords               rms   -26.1 dB  peak     1.5  crest    29.5 dB  bar swing     1.9 dB  last-first     1.2 dB
p_House_Lead                 rms   -25.5 dB  peak     1.0  crest    25.6 dB  bar swing     5.7 dB  last-first    -2.6 dB
p_Jazz_Arp                   rms   -27.7 dB  peak     0.4  crest    20.0 dB  bar swing     2.1 dB  last-first     0.2 dB
p_Jazz_Bass                  rms   -24.7 dB  peak     0.5  crest    19.2 dB  bar swing     1.8 dB  last-first    -1.8 dB
p_Jazz_Chords                rms   -25.1 dB  peak     0.9  crest    23.9 dB  bar swing     1.4 dB  last-first    -1.4 dB
p_Jazz_Lead                  rms   -27.4 dB  peak     0.7  crest    24.0 dB  bar swing     7.1 dB  last-first    -4.7 dB
p_Pop_Arp                    rms   -20.5 dB  peak     1.0  crest    20.6 dB  bar swing     4.6 dB  last-first     2.7 dB
p_Pop_Bass                   rms   -24.3 dB  peak     0.6  crest    20.1 dB  bar swing     1.8 dB  last-first    -1.3 dB
p_Pop_Chords                 rms   -17.6 dB  peak     1.4  crest    20.4 dB  bar swing     4.8 dB  last-first     3.1 dB
p_Pop_Lead                   rms   -33.2 dB  peak     0.3  crest    23.2 dB  bar swing     6.0 dB  last-first    -0.0 dB
p_Punk_Arp                   rms   -25.7 dB  peak     0.8  crest    24.2 dB  bar swing     2.8 dB  last-first    -1.7 dB
p_Punk_Bass                  rms   -23.8 dB  peak     0.9  crest    23.2 dB  bar swing     2.0 dB  last-first    -0.5 dB
p_Punk_Chords                rms   -24.9 dB  peak     0.6  crest    20.3 dB  bar swing     1.9 dB  last-first    -1.9 dB
p_Punk_Lead                  rms   -22.8 dB  peak     0.3  crest    13.5 dB  bar swing     2.0 dB  last-first    -0.1 dB
p_Soul_Arp                   rms   -23.3 dB  peak     1.0  crest    23.3 dB  bar swing     3.2 dB  last-first    -2.5 dB
p_Soul_Bass                  rms   -22.9 dB  peak     0.8  crest    20.8 dB  bar swing     2.7 dB  last-first    -0.1 dB
p_Soul_Chords                rms   -23.3 dB  peak     1.0  crest    23.5 dB  bar swing     3.7 dB  last-first     1.6 dB
p_Soul_Lead                  rms   -31.4 dB  peak     0.7  crest    28.2 dB  bar swing     2.3 dB  last-first     1.2 dB
```

Read: velocity moves the centroid 3.3 st on nylon, 8.1 st on steel, 3.7 st on the humbucker, 3 st on the driven lead (real: 2 to 4 st
from soft to hard); attack 21 to 12 ms on nylon (finger), 10.7 ms flat on steel, 6.6 ms flat on the humbucker. Halo at .15-.4 s: nylon
-38 dB, steel -30, humbucker -46 (a real guitar in a room keeps 25 to 35 dB). Chords ring -17 to -27 dB at .1-.5 s after release. Strummed
chord phrases on Funk Single Coil, Parlour Blues, Steel Guitar and Campfire Strum touch the 1.5 ceiling at v .8.

### Performances

Per style and role (n phrases; n/bar notes per bar; sound = share of time sounding; s/hit strings per strum; full = five-or-six-string
hits per bar; chk = muted hits per strum event; palm = palm-muted share of picks and strums; stag = strum spread in ms at Strum .35;
vel% = velocity spread; mt16 = empty sixteenths; same = bars identical to the one before (same rhythm and shape, strings counted from the bar's lowest; phrases under 3 bars left out, cycle 4); vib bend slid ham harm per 8 bars; endSD = spread
of picked-note ends in ms once the engine has played them; push ms (negative = early); phr8 = phrases per 8 bars; rest = beats between
phrases; clmx = where the loudest bar falls, 0 first bar, 1 last):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx
Ambient / Arp             10    4.0   100%  0.00 0.00    0%    0%    0.0     9%    75%   83%   0.0  0.0  0.0  0.0  0.0  575.3   1.9   1.6  0.0 0.61
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   11%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65
Ambient / Lead            10    1.8    54%  0.00 0.00    0%    0%    0.0    15%    89%    3%   1.2  0.0  0.2  1.4  0.0  178.1   4.0   4.2  4.3 0.29
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%    7.0    12%    59%    2%   0.0  0.0  0.0  0.0  0.0  414.8   1.0   4.6  0.9 0.54
Blues / Bass              20    8.4    84%  0.00 0.00    0%  100%    0.0    10%    48%   46%   0.0  0.0  0.0  0.0  0.0   35.5   0.0   2.1  0.0 0.56
Blues / Chords            20   21.2    75%  3.24 0.00   20%   28%   20.0    18%    57%    0%   0.0  0.0  0.0  0.0  0.0    0.0   2.0   2.1  0.0 0.62
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    1%   3.7  3.9  0.5  2.4  0.0   57.8   2.0   6.2  1.8 0.28
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    4%   0.0  0.0  0.0  0.0  0.0  419.8   0.5   2.7  0.0 0.29
Country / Bass            15    4.4    93%  0.00 0.00    0%    0%    0.0     9%    72%   20%   0.0  0.0  0.0  3.2  0.0   16.9   0.0   2.7  0.0 0.53
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   20.0    23%    56%   76%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49
Country / Lead            15    2.8    59%  0.00 0.00    0%    3%    0.0    13%    83%    0%   1.7  3.7  0.3  3.6  0.0   84.6   0.0   4.9  1.7 0.31
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   20.0    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  124.5  -0.1   6.9  1.2 0.47
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   20%   0.0  0.0  0.7  0.0  0.0   16.6  -3.3   2.9  0.0 0.27
Hard rock / Chords        20   14.7    81%  2.75 0.00   36%   37%    7.0    14%    61%   28%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   2.9  0.0 0.50
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   19%    0.0    15%    54%    0%   0.2  1.8  0.8  9.0  0.0   23.1  -2.0   5.4  0.8 0.73
Heavy metal / Arp         22    8.0    83%  0.00 0.00    0%  100%    0.0    11%    50%   33%   0.0  0.0  0.0  0.0  0.0   13.3  -3.0   5.0  0.0 0.44
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%    6%   0.0  0.0  0.0  0.0  0.0   17.6  -3.6   5.1  0.0 0.25
Heavy metal / Chords      23   22.2    91%  2.94 0.00   51%   60%    7.0    11%    43%   26%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.13
Heavy metal / Lead        22    7.4    82%  0.00 0.00    0%   55%    0.0    12%    54%    2%   0.0  0.0  0.0  6.2  0.0   22.9  -3.0   7.5  0.5 0.36
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  190.8  -0.4   4.2  0.6 0.55
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%   26%   0.0  0.0  0.0  0.0  0.0   11.8   0.0   3.2  0.0 0.59
House / Chords            18   13.6    28%  2.79 0.00   43%  100%    7.0     6%    64%   22%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.52
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56
Jazz / Chords             20   12.6    45%  3.00 0.00    0%    0%   20.0     8%    74%   12%   0.0  0.0  0.0  0.0  0.0    0.0   0.6   3.2  0.8 0.40
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%    6%   0.0  0.0  0.0  0.0  0.0  346.0  -0.2   3.3  0.2 0.64
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   31%   0.0  0.0  0.0  0.0  0.0   11.0   0.0   2.8  0.0 0.49
Pop / Chords              13   22.3    86%  2.62 0.00   33%    0%   20.0    21%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.51
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28
Punk / Arp                17    8.0    83%  0.00 0.00    0%  100%    0.0    11%    50%   37%   0.0  0.0  0.0  0.0  0.0   12.0  -3.0   2.8  0.0 0.51
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0    10%    50%   46%   0.0  0.0  0.0  0.0  0.0   15.6  -4.0   2.9  0.0 0.41
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.0     8%    52%   22%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44
Punk / Lead               17    7.3    80%  0.00 0.00    0%   22%    0.0    14%    54%    0%   0.1  0.0  0.0  9.1  0.0   29.1  -5.0   5.9  0.8 0.57
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   12%   0.0  0.0  0.0  0.0  0.0  131.6   1.8   4.6  0.4 0.57
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    2%   0.0  0.0  0.0  0.0  0.0  179.1   2.7   3.3  0.0 0.78
Soul / Chords             18   16.7    83%  2.43 0.00   65%    0%    7.0    16%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   3.0   3.3  0.0 0.41
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16

ALL / Arp                170    7.7    89%  0.82 0.08    0%   48%    3.2    12%    56%   20%   0.0  0.0  0.0  0.0  0.0  217.7  -0.0   3.9  0.4 0.50
ALL / Bass               175    7.0    87%  0.00 0.00    0%   58%    0.0    10%    57%   21%   0.0  0.0  0.1  0.3  0.1   35.3  -0.8   2.9  0.0 0.48
ALL / Chords             175   17.7    75%  2.92 0.00   27%   29%   15.1    13%    57%   20%   0.0  0.0  0.0  0.0  0.0    0.0  -0.3   3.1  0.2 0.45
ALL / Lead               170    4.4    65%  0.00 0.00    0%   12%    0.0    13%    73%    1%   1.6  1.1  0.3  4.4  0.0   64.9  -0.1   5.6  1.5 0.36
```

### Targets

From measured playing where a number exists (the prompt, section 4 and the style table), else the guitarist's estimate (marked ~):

| Measurement | Target |
| --- | --- |
| Strummed six strings, spread | 26 to 62 ms (acoustic styles); 5 to 12 ms punk; 7 to 15 ms house; 60 to 100 ms ambient |
| Picked-note end spread | above 15 ms |
| Lead sounding share | 50 to 65 % (riff leads in metal, hard rock, punk ~75 to 85 %) |
| Vibrato | at most one held note in three; bends 1 to 2 a phrase; slides 1 per 8 bars, none in metal or punk |
| Strings per hit, sixteenth styles | at most 3.5; full chords on 1 to 2 accents a bar |
| Heavy metal chords | palm 60 to 80 %, strings per hit 2 to 3, identical bars 50 to 75 %, pushes 3 to 5 ms early |
| Hard rock chords | sounding 55 to 70 %, rests every bar, fills at phrase ends only |
| Punk chords | stagger 5 to 12 ms, strings per hit 3 to 5, velocity spread under 10 % |
| Country | bass alternates root and fifth 80 %, lead ghosts 20 to 40 %, double stops in leads |
| Jazz chords | strings per hit 3 to 4, pushes 2 to 10 ms early, lead landings on chord tones 70 % |
| Soul chords | chk 30 to 50 % of strums, hammers 2 to 4 per 8 bars, chords on strings 1 to 3 |
| Blues | swing 1.6 to 2.2, bends 1 to 2 a phrase on chord tones, a turnaround in the last two bars |
| House chords | chk 50 to 70 %, open full chords at most 2 a bar, stagger 7 to 15 ms |
| Pop chords | open strings in 60 % of voicings, the pattern repeats every 2 bars, velocity up 10 to 20 % across 8 bars |
| Ambient | stagger 60 to 100 ms, sounding 85 % or more, notes per bar under 3 |
| Velocity to brightness | 2 to 4 st from v .3 to v .9 (~); attack to 90 %: steel pick 5 to 11 ms, finger 11 to 25 ms, electrics 2 to 6 ms |
| Halo at .15-.4 s | within 8 dB of the recordings: acoustics -25 to -35 dB, electrics through their chain the same (~) |
| Driven electrics' centroid | within 1.5 st of the amped recordings (today 1.8 to 6.7 st dark, `dev/GUITAR.md` round 5) |
| Bench scores | each cycle on a model aims 1 point lower, none worse by 0.3 |
| Presets at full velocity | under a quarter of the Guitars rows at the 1.5 ceiling (~; today 54 of 200) |
| CPU | under 12 % of a core with 16 notes (Twelve-String 11.6 and Mandolin 11.1 are the guards) |

### Worst ten (ranked, the first cycles take them from the top)

1. (A) Driven electrics sit 1.8 to 6.7 st darker than amped recordings and have no amp stage: a distortion type plus a cabinet.
2. (A) Electric halo at .15-.4 s is -46 dB (humbucker) against -25 to -35 real: no room in the cabinet. [cycle 3: within 8 dB through the presets' chain; the humbucker alone -40.5]
3. (B) Soul chords: chk 65 % (target 30 to 50), hammers 0 per 8 bars (target 2 to 4).
4. (B) Hard rock chords sound 81 % of the time (target 55 to 70), no rests. [cycle 4: 62 %, a rest every bar]
5. (B) Heavy metal chords repeat only 26 % of bars (target 50 to 75: a riff repeats). [cycle 4: 71 % with the shape-aware count]
6. (B) Country leads have no muted ghosts (0 %, target 20 to 40) and the bass alternation is unmeasured.
7. (A) Steel brightness moves 8.1 st from v .3 to .9 (target 2 to 4); nylon attack 21 ms at v .3.
8. (B) Acoustic strums (Country, Pop, Jazz chords) spread 20 ms (real six-string strums 26 to 62).
9. (A) 54 of 200 Guitars presets reach the 1.5 ceiling with a three-note chord at v 1.
10. (B) Heavy metal and Punk picking end spread 12 to 13 ms (target above 15); Pop chords' two-bar repeat unmeasured.

## Cycles

Amp notes: `dev/bench/ampcmp.py` (presets through their chain against the amped recordings, `/tmp/ampnote` from `dev/bench/ampnote.cpp`, `Param=value` overrides), `tools/amps_113.py` (which rows got which amp). The clean electric rows went through the Clean Amp in cycle 3 (`tools/amps_113.py clean`).

| # | Hat | Item | Hypothesis (number to move) | Result | Accepted | Commit |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | A | Worst 1: driven electrics dark, no amp stage | Four amp types in the distortion list (Clean, Crunch, Lead, Bass: a first stage whose bias slides with the note, a passive tone stack on Tone, a sagging power stage, the transformer's top; the cabinet follows any sound through an amp); 20 driven Guitars rows moved onto them and re-levelled. Move: driven presets' centroid at .4 s within 1.5 st of the amped recordings (was -6.5 Overdriven Lead, -2.7 Overdriven Single Coil, -11.4 Crunch Rhythm); halo at .15-.4 s within 8 dB of -10.7 | Overdriven Lead +2.0 / -1.2 st, halo -11.8 (real -10.7); Overdriven Single Coil +2.7 / +0.2, halo -14.5 (real -12.2); Crunch Rhythm -0.0 / -6.2, halo -17.0; Metal Rhythm +2.3 / -6.3 (palm-muted by design, its .4 s is the mute). Probe: Overdriven Lead E4 centroid +600 Hz, attack 6 -> 2.5 ms, halo +4 to +8 dB; Crunch Rhythm chord rings 11 dB longer. Guards: bare-model scores untouched (no model change), 22 distortions loudness within 11.6 dB and the closest pair 17 dB apart, presets at the ceiling 54 (unchanged), EngineTest 0 failed + a new check that a 1.12 project keeps its distortion type, Mac shim 0 failed | yes | 0ef92c2 |
| 2 | B | Worst 3 (Soul chords, House chords after the chk count was fixed to count events) | Soul: after the full chord on 1 and 3, one in five chords gets a hammer-on embellishment (the middle of the top three strings up a whole step and pulled back). House: muted sixteenths on the e and the a around the skank (.6 / .7 a beat). Move: Soul hammers 0 -> 2 to 4 embellishments per 8 bars, House chk 21 % -> 50 to 70 % of strum events | Soul hammers 6.0 notes per 8 bars (3 embellishments), chk 31 %; House chk 52 %, strings per hit 2.71. Found and fixed on the way: the pass builder trimmed a chord's string to exactly the hammer's start, so the engine released it in the same block and the hammer started a fresh voice (no takeover); now a hammer, slide or bend keeps a tick of overlap on a strummed string too (`Chops.h` trim). Trace: Tallow Chords, the hammer takes over v58 with a 3 ms glide. Guards: probe parts unchanged within .5 dB, peaks the same, EngineTest 0 failed, Mac shim 0 failed | yes | 3d11ad1 |
| 3 | A | Worst 2 (electric halo) | First try, reverted: a room cluster after the cabinet (six reflection taps 5 to 24 ms, low-passed at 4 kHz). It moved the halo by 0.4 dB at most: a comb on a periodic tone puts nothing between the partials. Sympathetic strings four times stronger (bench env GSYMP 2.8e-3) add 2 to 4.5 dB of halo but darken the centroid 0.5 to 2 st, not taken. Measured through the presets' own reverb (`ampcmp.py fx`) the clean electrics already sit within 8 dB of the recordings (Single Coil Clean -23.3 vs -22.3 real), so worst 2 is mostly a reverb-off reading. Taken instead: the 51 clean electric Guitars rows (`tools/amps_113.py clean`) go through the Clean Amp (drive .3, Tone by pickup .5 / .7 / .75, mix .7) and are re-levelled. Move: clean presets' centroid within 1.5 st of the clean recording at 50 ms and .4 s (was Single Coil Clean -2.1 / -1.0, Humbucker Clean -3.7 / -2.2, Jazz Box Ballad -4.2 / -2.5) | Single Coil Clean -1.4 / -0.4 st, Humbucker Clean -2.0 / -0.6, Jazz Box Ballad -3.1 / -1.5 (with their reverb on -1.3 / +0.1, -2.0 / -0.5, -3.1 / -0.7); halo through the chain -23.8, -26.1, -27.0 against -22.3, -22.3, -19.9 real (all within 8 dB). Probe: Humbucker Clean E4 centroid +50 to +190 Hz, halo at .15-.4 s +4.6 to +5.4 dB at v .6 and .9 (-45.9 -> -40.5), attack at v .9 6.5 -> 3.5 ms; Humbucker Clean and Jazz Box Ballad chords hold 1.7 dB louder and ring 1.6 to 1.8 dB longer. Guards: parts on clean presets move -1.4 to +2.5 dB rms (Punk Arp +2.5 with the crest 1.4 dB lower: the amp's sag), peaks all at or under 1.3, presets at the ceiling 54 -> 52, no model change (bare scores untouched), EngineTest 0 failed, Mac shim 0 failed | yes | db3ad74 |
| 4 | B | Worst 4 and 5 (Hard rock chords sound 81 %, Heavy metal chords repeat 26 % of bars) | Hard rock: the chug pattern's muted eighths are short (3 ticks, not 5) and beat 4 is a rest in every bar but the phrase's last, which fills it; the on-the-beat pattern rings 1 and 3, keeps 2 short under the palm, rests on 4, and only the last bar plays 4 and the up stroke into the next phrase. Heavy metal: the riff is one bar played again (the two-bar seed is gone for metal), the chug pattern opens the chord on the one of every bar and on one syncopation kept for the section, the power chord stays on the same string pair up to fret 9 (`power(stay=True)`), and the last bar turns the riff around (the syncopation moves, the gallop rings on 4, the half-time pattern pushes the chord into the next phrase). Measure change: identical bars now count a bar moved to other strings as the same (strings relative to the bar's lowest: a riff moved by a fourth is the riff), and phrases of 1 or 2 bars are left out of the average (nothing to repeat). Under that count the old library read Heavy metal 62 %, Hard rock 48 %. Move: Hard rock sounding 81 -> 55 to 70 %, Heavy metal identical bars -> 50 to 75 % | Hard rock chords sounding 62 %, 12.7 notes per bar, a rest every bar, the fill in the last bar; Heavy metal chords identical bars 71 % (4-bar riffs 67 %), palm 61 %, strings per hit 2.93. Hard rock identical bars 30 % (the two-bar pattern stays). Guards: probe parts unchanged (Hard rock Chords part within .5 dB, peaks the same), 690 performances, EngineTest 0 failed, Mac shim 0 failed | yes | c09657d |

## Review 1 (cycle 5, after c09657d)

Scores against the recordings: unchanged from the baseline (no model changed in cycles 1 to 4): Nylon 20.77, Steel 18.02, Single Coil 20.26, Jazz 16.31, Banjo 19.81.

CPU, 16 notes held, bare model (within the baseline's noise):

```
Nylon Guitar     6.8 % of a core with 16 notes
Steel Guitar     7.8 % of a core with 16 notes
Parlour Guitar   7.5 % of a core with 16 notes
Twelve-String   11.2 % of a core with 16 notes
Single Coil Guitar   7.7 % of a core with 16 notes
Humbucker Guitar   7.7 % of a core with 16 notes
Jazz Guitar      7.3 % of a core with 16 notes
Ukulele          6.6 % of a core with 16 notes
Mandolin        10.7 % of a core with 16 notes
Banjo            6.0 % of a core with 16 notes
```

Guitars presets at full velocity: 52 of 200 reach the 1.5 ceiling (was 54).

Probe notes and chords against the baseline (parts: the ones on amped or clean electric presets moved -1.4 to +2.5 dB RMS, peaks all at or under 1.3; the rest unchanged):

```
c_Campfire_Strum             held   -30.8 ( +0.0) dB  ring   -20.0 ( +0.0) dB  late   -29.5 ( +0.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -18.7 ( +2.8) dB  ring   -11.7 (+11.5) dB  late   -19.2 (+13.3) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.2 ( +1.7) dB  ring   -22.2 ( +1.6) dB  late   -31.5 ( +1.7) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.5 ( +1.8) dB  ring   -15.6 ( +1.8) dB  late   -22.2 ( +2.1) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -27.9 ( +0.0) dB  ring   -27.3 ( +0.0) dB  late   -42.1 ( +0.0) dB  peak     1.2 ( +0.0)
c_Steel_Guitar               held   -29.3 ( +0.0) dB  ring   -20.9 ( +0.0) dB  late   -30.4 ( +0.0) dB  peak     1.1 ( +0.0)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1320.7 (+52.6) Hz  halo   -45.3 ( +0.8)   -32.2 ( +0.1)   -15.5 ( -0.0) dB  late    -8.7 ( +0.6) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     6.6 ( -0.0) ms  centroid  1579.5 (+130.0) Hz  halo   -41.3 ( +4.6)   -32.1 ( +0.3)   -15.5 ( -0.0) dB  late    -8.1 ( +1.3) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.5 ( -3.0) ms  centroid  1765.7 (+191.2) Hz  halo   -40.5 ( +5.4)   -31.7 ( +0.4)   -15.3 ( -0.1) dB  late    -7.7 ( +2.0) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    20.9 ( +0.0) ms  centroid   774.5 ( +0.0) Hz  halo   -37.8 ( +0.0)   -28.0 ( +0.0)   -11.4 ( +0.0) dB  late   -12.7 ( +0.0) dB  peak     0.3 ( +0.0)
n_Nylon_Guitar_6             attack    15.5 ( +0.0) ms  centroid   853.9 ( +0.0) Hz  halo   -37.0 ( +0.0)   -28.9 ( +0.0)   -12.2 ( +0.0) dB  late   -12.9 ( +0.0) dB  peak     0.6 ( +0.0)
n_Nylon_Guitar_9             attack    12.4 ( +0.0) ms  centroid   934.2 ( +0.0) Hz  halo   -37.1 ( +0.0)   -29.8 ( +0.0)   -12.9 ( +0.0) dB  late   -12.9 ( +0.0) dB  peak     0.9 ( +0.0)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2274.3 (+513.1) Hz  halo   -19.4 ( +4.6)   -24.6 ( +4.1)   -17.8 ( -2.5) dB  late    -0.2 ( +5.3) dB  peak     0.3 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2604.2 (+595.6) Hz  halo   -16.1 ( +6.5)   -19.5 ( +4.1)   -17.5 ( -2.3) dB  late     0.6 ( +3.9) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2754.4 (+662.3) Hz  halo   -17.4 ( +8.2)   -19.6 ( +4.0)   -20.2 ( -4.7) dB  late     0.9 ( +3.0) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( +0.0) ms  centroid  1227.2 ( +0.0) Hz  halo   -29.5 ( +0.0)   -29.2 ( +0.0)   -16.4 ( +0.0) dB  late   -15.7 ( +0.0) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_6             attack    10.7 ( +0.0) ms  centroid  1602.1 ( +0.0) Hz  halo   -30.6 ( +0.0)   -29.8 ( +0.0)   -17.1 ( +0.0) dB  late   -15.7 ( +0.0) dB  peak     0.6 ( +0.0)
n_Steel_Guitar_9             attack    10.6 ( +0.0) ms  centroid  1964.0 ( +0.0) Hz  halo   -30.3 ( +0.0)   -29.7 ( +0.0)   -16.8 ( +0.0) dB  late   -15.7 ( +0.0) dB  peak     0.9 ( +0.0)
```

Performances after cycle 4 (identical bars with the shape-aware count):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx
Ambient / Arp             10    4.0   100%  0.00 0.00    0%    0%    0.0     9%    75%   83%   0.0  0.0  0.0  0.0  0.0  575.3   1.9   1.6  0.0 0.61
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65
Ambient / Lead            10    1.8    54%  0.00 0.00    0%    0%    0.0    15%    89%    3%   1.2  0.0  0.2  1.4  0.0  178.1   4.0   4.2  4.3 0.29
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%    7.0    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.8   1.0   4.6  0.9 0.54
Blues / Bass              20    8.4    84%  0.00 0.00    0%  100%    0.0    10%    48%   45%   0.0  0.0  0.0  0.0  0.0   35.5   0.0   2.1  0.0 0.56
Blues / Chords            20   21.2    75%  3.24 0.00   10%   28%   20.0    18%    57%    0%   0.0  0.0  0.0  0.0  0.0    0.0   2.0   2.1  0.0 0.62
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    1%   3.7  3.9  0.5  2.4  0.0   57.8   2.0   6.2  1.8 0.28
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  419.8   0.5   2.7  0.0 0.29
Country / Bass            15    4.4    93%  0.00 0.00    0%    0%    0.0     9%    72%   20%   0.0  0.0  0.0  3.2  0.0   16.9   0.0   2.7  0.0 0.53
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   20.0    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49
Country / Lead            15    2.8    59%  0.00 0.00    0%    3%    0.0    13%    83%    0%   1.7  3.7  0.3  3.6  0.0   84.6   0.0   4.9  1.7 0.31
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   20.0    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  124.5  -0.1   6.9  1.2 0.47
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   16.6  -3.3   2.9  0.0 0.27
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    7.0    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   19%    0.0    15%    54%    0%   0.2  1.8  0.8  9.0  0.0   23.1  -2.0   5.4  0.8 0.73
Heavy metal / Arp         22    8.0    83%  0.00 0.00    0%  100%    0.0    11%    50%  100%   0.0  0.0  0.0  0.0  0.0   13.3  -3.0   5.0  0.0 0.44
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   17.6  -3.6   5.1  0.0 0.25
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    7.0    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16
Heavy metal / Lead        22    7.4    82%  0.00 0.00    0%   55%    0.0    12%    54%    5%   0.0  0.0  0.0  6.2  0.0   22.9  -3.0   7.5  0.5 0.36
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  190.8  -0.4   4.2  0.6 0.55
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   11.8   0.0   3.2  0.0 0.59
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    7.0     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56
Jazz / Chords             20   12.6    45%  3.00 0.00    0%    0%   20.0     8%    74%   18%   0.0  0.0  0.0  0.0  0.0    0.0   0.6   3.2  0.8 0.40
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.0  -0.2   3.3  0.2 0.64
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   11.0   0.0   2.8  0.0 0.49
Pop / Chords              13   22.3    86%  2.62 0.00   16%    0%   20.0    21%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.51
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28
Punk / Arp                17    8.0    83%  0.00 0.00    0%  100%    0.0    11%    50%  100%   0.0  0.0  0.0  0.0  0.0   12.0  -3.0   2.8  0.0 0.51
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0    10%    50%  100%   0.0  0.0  0.0  0.0  0.0   15.6  -4.0   2.9  0.0 0.41
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.0     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44
Punk / Lead               17    7.3    80%  0.00 0.00    0%   22%    0.0    14%    54%    0%   0.1  0.0  0.0  9.1  0.0   29.1  -5.0   5.9  0.8 0.57
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  131.6   1.8   4.6  0.4 0.57
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.1   2.7   3.3  0.0 0.78
Soul / Chords             18   17.2    86%  2.44 0.00   31%    0%    7.0    16%    38%    0%   0.0  0.0  0.0  6.0  0.0    0.0   3.0   3.3  0.0 0.61
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16

ALL / Arp                170    7.7    89%  0.82 0.08    0%   48%    3.2    12%    56%   37%   0.0  0.0  0.0  0.0  0.0  217.7  -0.0   3.9  0.4 0.50
ALL / Bass               175    7.0    87%  0.00 0.00    0%   58%    0.0    10%    57%   38%   0.0  0.0  0.1  0.3  0.1   35.3  -0.8   2.9  0.0 0.48
ALL / Chords             175   17.6    73%  2.91 0.00   14%   30%   15.1    13%    55%   26%   0.0  0.0  0.0  0.6  0.0    0.0  -0.3   3.4  0.2 0.50
ALL / Lead               170    4.4    65%  0.00 0.00    0%   12%    0.0    13%    73%    1%   1.6  1.1  0.3  4.4  0.0   64.9  -0.1   5.6  1.5 0.36
```

Checkpoint: `checkpoints/Checkpoint 1 (cycle 5) - amps, clean electrics, soul, house, hard rock, metal.mp3` (+ timings, 3:45; ten before/after pairs from the probe set, assembled by `dev/bench/checkpoint_113.py`), `checkpoints/ledger-cycle5.md`.

### Worst ten, rebuilt

1. (A) [cycle 6: built] Track A2: the cabinet has no microphone and no room: the humbucker's halo alone is -40.5 dB (target -25 to -35), every electric model gets one fixed cabinet. A mic blend on Tone (close to far: the far mic's high roll-off and its early reflections) is the second try at the room; a second failure closes A2.
2. (A) [cycle 8: built] Track A3: the eight named sounds (Clean Single Coil, Compressed Country, British Crunch, Stacked Lead, Jazz Hollow Body, Twelve-String Chime, Fingerstyle Steel, Studio Nylon) do not exist yet.
3. (A) Track A4, worst 7: steel brightness moves 8.1 st from v .3 to .9 (target 2 to 4); the humbucker's attack is 6.6 ms flat at v .3 and .6 (electrics 2 to 6): velocity should be the pick (depth, speed, angle), not a gain.
4. (B) [cycle 7: 36 ms] Acoustic strums (Country, Pop, Jazz, Blues chords) spread 20 ms; real six-string strums spread 26 to 62 ms.
5. (B) [cycle 9: 32 %, bass 74 %] Country leads have 3 % muted ghosts (target 20 to 40); the bass's root-fifth alternation is still unmeasured.
6. (B) Heavy metal and Punk picking end spread 12 to 13 ms (target above 15 ms); their arps and basses repeat 100 % of bars with no last-bar change.
7. (B) Pop chords: the two-bar repeat, the open-string share and the velocity rise across 8 bars are unmeasured; the consecutive-bar count reads 0 %.
8. (A) 52 of 200 Guitars presets still reach the 1.5 ceiling with a three-note chord at v 1.
9. (B) Hard rock and Punk leads carry 9 hammer-ons per 8 bars; a punk riff has few.
10. (B) Jazz lead landings on chord tones, the Blues turnaround and the House/Pop bass variation are unmeasured.

Plan: cycle 6 (A) worst 1, cycle 7 (B) worst 4, cycle 8 (A) worst 2, cycle 9 (B) worst 5, cycle 10 review.
| 6 | A | Worst 1 (track A2: the cabinet has no microphone and no room) | The cabinet's microphone sits on Tone (`Effects.h` cabinet()): Tone up is a close mic on the cone's axis (the proximity lift under 120 Hz, little of the room), Tone down moves it off the axis and back (a 1-pole roll-off from 4.6 kHz at Tone 0 that is out of the way from Tone .6 up, where the presets sit; a thinner low end) and the room's first reflections come in: four taps a side at 5.9 to 26.3 ms, different times and signs on the two sides, each side summing to zero, their share .1 + .9 (1 - Tone)^2. Tone keeps its amp tone-stack job, so one knob moves the whole picture from dark-and-roomy to bright-and-close. Two tunings were measured and thrown out first: a roll-off from 4 kHz and 2.5 dB of proximity darkened every preset 0.5 to 1 st at its own Tone and put 54 presets at the ceiling; centring the roll-off on Tone .6 at 10 kHz still cost 0.4 st. The reflections are an LTI stage and change nothing between a held note's partials: the halo item is closed as met through the chain (cycle 3). Move: Tone 0 to 1 should move the centroid at least 3 st; reflections at 10 to 30 ms within -10 to -25 dB of the direct sound at the far end and under -25 dB close; the two sides should differ | Cabinet impulse (`dev/bench/cabir_113.cpp`, humbucker box): reflections at 10 to 30 ms -12.2 dB (Tone 0), -17.6 (.3), -24.3 (.6), -30.2 (1), L/R difference 1.0 to .54 (was none: -33.8 dB and mono). Tone sweep on Humbucker Clean: centroid -5.0 / -3.9 st at Tone 0 to -1.0 / +0.5 at Tone 1 (4 to 4.4 st); Overdriven Lead -3.3 / -7.4 to +3.2 / +0.1 (6.5 to 7.5 st). At the presets' own Tone the ampcmp centroids sit within .3 st of cycle 3 (Humbucker Clean -2.0 / -0.6 unchanged, Overdriven Lead +1.9 / -1.3). Guards: probe notes' centroid -13 to -21 Hz, halos within .1 dB, chords within .2 dB, parts within .2 dB RMS, peaks the same, presets at the ceiling 52, no model change (scores untouched), the cabinet's cost is four taps and two one-pole stages a sample per synth, EngineTest 0 failed, Mac shim 0 failed. One oddity logged: Humbucker Clean's attack to 90 % at v .9 reads 9.5 ms (was 3.5) because the reflections lift the envelope past the 90 % mark a little later; at v .3 and .6 it is unchanged (6.7 / 6.6 ms). Guide note for the final: Tone on an amp = tone stack + mic place | yes | 53bcd2e |
| 7 | B | Worst 4 (acoustic strums spread 20 ms, real six-string strums 26 to 62) | The engine's stagger class 2 (the acoustic styles: Country, Pop, Jazz, Blues) sweeps six strings in 42 ms times (.5 + Strum), 20 before (`Synth.h` chopPerform kMs): 36 ms at Strum .35, 34 to 40 across the presets' .3 to .45; a four-string hit inside it spreads about half of that, an upstroke on the top three a third, and the human factor still varies each stroke by up to 30 %. Classes 1 (7 ms, punk, funk, rock) and 3 (70 ms, ambient) are untouched; the knob sweep for played chords is class 0 and untouched. perfmeas reports the classes at their real six-string value now (class 1 5.95, class 2 35.7). Move: Country, Pop, Jazz, Blues chords' stagger 20 -> 26 to 62 ms | Blues, Country, Jazz, Pop chords 35.7 ms (six-string, Strum .35); rock, punk, soul, house 5.9; ambient 59.5. Guards: probe parts within .3 dB RMS (Pop Chords -0.3, peak 1.4 unchanged), peaks the same, the library unchanged (690 performances), EngineTest 0 failed (the phrase-strum check is on class 1), Mac shim 0 failed. CI note: c09657d's run 50907015909 had its mac job cancelled by GitHub before any step ran (Windows passed): a runner hiccup, not the code; 53bcd2e's run tests both | yes | 823b827 |
| 8 | A | Worst 2 (track A3: the eight named sounds) | `tools/named_113.py` writes eight rows as the first eight of the Guitars subcategory (before Nylon Guitar; projects save presets by name, so the shift is safe), each one guitar through one chain on the 1.13 amps, levelled once with finish_14, tagged (tags_15 imports named_113), measured in the character table (1,261 presets). Clean Single Coil: single coil, middle pickup, Clean Amp drive .25, spring reverb. Compressed Country: single coil at the bridge (Pickup .7), hard pick, Clean Amp with Tone .35, the three-band compressor pushed 5 dB at ratio 3 to 4, a slapback echo, a dry studio. British Crunch: humbucker, Lead Amp drive .7 Tone .9, a room. Stacked Lead: humbucker at the bridge, Lead Amp drive .8, solo mode with a 60 ms glide, echo and hall. Jazz Hollow Body: jazz box at the neck, Tone .45, Clean Amp drive .2 Tone .8. Twelve-String Chime: twelve-string, hard pick near the bridge (Pick .8, Position .65), wide strum, chamber. Fingerstyle Steel: steel with fingers (Pick .35), Position .6, Human .4, a room. Studio Nylon: nylon, Pick .45, Position .6, a dry studio. Tuned by `ampcmp.py` against the nearest recording (pairs added, plus the plain Steel, Nylon and Twelve String for reference); Ins knobs can be overridden on the bench now. Move: each electric within 1.5 st of its recording at .4 s and its halo within 8 dB; each acoustic closer to its recording than the plain preset of the same guitar | At 50 ms / .4 s: Clean Single Coil -1.0 / -0.0 st (halo -26.2 vs -22.3), Compressed Country +0.7 / +1.7 (-24.2), British Crunch +1.8 / -2.4 (-12.8 vs -10.7; the Lead Amp's sustain is dark like Overdriven Lead's -1.3), Stacked Lead +0.2 / -0.1 (-13.6 vs -12.2), Jazz Hollow Body -1.1 / -0.1 (-30.4 vs -19.9: the recording has room), Twelve-String Chime -6.1 / -2.0 against the steel (the plain Twelve String -7.5 / -3.1), Fingerstyle Steel -11.5 / -5.6 (the plain Steel Guitar -8.9 / -5.0: fingers are darker, by design), Studio Nylon -7.6 / -2.6 (the plain Nylon Guitar -9.6 / -7.0). Finding for worst 3: the plain acoustics sit 7.5 to 9.6 st under the recordings at 50 ms and 3 to 7 st at .4 s on this bench (the pick's brightness and the body's top), the number cycle 9 or 11 goes after. Guards: peaks 0.28 to 1.19 (Fingerstyle Steel and Twelve-String Chime trimmed 1.5 and 1 dB by hand from 1.46 / 1.44), presets at the ceiling 52, probe set untouched by new rows, EngineTest 0 failed (1,262 played with Init), Mac shim 0 failed | yes | d414652 |
| 9 | B | Worst 5 (Country leads have 3 % muted ghosts, target 20 to 40; the bass alternation unmeasured) | Chicken picking: before a lead note that comes 6 ticks or more after the one before, the pick lands dead on its string 3 ticks early (a 2-tick muted cluck at vel .36 to .46) 45 % of the time; the engine's chokeIn stops the ringing note when the pick lands, so the cluck shortens the note before it the way a hand does. Clucks are not notes for the density cap. The bass's walk-up fills go from 60 to 45 % of chord changes: the root-fifth alternation is the style. perfmeas has a new column: alt = share of consecutive bass pitch changes a fourth or fifth apart. Move: Country lead palm 3 -> 20 to 40 %; bass alternation toward 80 % | Country lead palm (muted picks) 32 %, 3.6 notes per bar (was 2.9), sounding 58 %; bass alternation 74 % (72 before the fill change; within a chord it is 100 %, one transition in four crosses a chord change and is whatever the progression gives, so 75 % is the ceiling of a four-beat alternating bass: met by construction). Guards: probe parts Country Lead +0.7 dB RMS, Country Bass -0.2, peaks the same, the rest unchanged, 690 performances, EngineTest 0 failed, Mac shim 0 failed. CI: 53bcd2e's run passed Windows and Mac (the zips job was cancelled by the next push, concurrency), 823b827's run was in progress at the check | yes | d1beaa3 |

## Review 2 (cycle 10, after d1beaa3)

Scores against the recordings: unchanged (no model change yet): Nylon 20.77, Steel 18.02, Single Coil 20.26, Jazz 16.31, Banjo 19.81. On the preset bench (`ampcmp.py`, 50 ms / .4 s) the plain acoustics read Steel Guitar -8.9 / -5.0 st, Nylon Guitar -9.6 / -7.0, Twelve String -7.5 / -3.1 against the FluidR3 acoustics: the pick and the top are the next sound item.

CPU, 16 notes held, bare model (unchanged):

```
Nylon Guitar     6.8 % of a core with 16 notes
Steel Guitar     7.7 % of a core with 16 notes
Parlour Guitar   7.5 % of a core with 16 notes
Twelve-String   11.1 % of a core with 16 notes
Single Coil Guitar   7.7 % of a core with 16 notes
Humbucker Guitar   7.4 % of a core with 16 notes
Jazz Guitar      7.2 % of a core with 16 notes
Ukulele          6.4 % of a core with 16 notes
Mandolin        11.0 % of a core with 16 notes
Banjo            6.1 % of a core with 16 notes
```

Guitars presets at full velocity: 52 of 208 reach the 1.5 ceiling. Presets 1,261 (eight named sounds added).

Probe notes and chords against the baseline:

```
c_Campfire_Strum             held   -30.8 ( +0.0) dB  ring   -20.0 ( +0.0) dB  late   -29.5 ( +0.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -18.6 ( +3.0) dB  ring   -11.8 (+11.5) dB  late   -19.3 (+13.3) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.2 ( +1.5) dB  late   -31.6 ( +1.7) dB  peak     0.6 ( -0.4)
c_Jazz_Box_Ballad            held   -17.3 ( +2.0) dB  ring   -15.5 ( +2.0) dB  late   -22.0 ( +2.3) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -27.9 ( +0.0) dB  ring   -27.3 ( +0.0) dB  late   -42.1 ( +0.0) dB  peak     1.2 ( +0.0)
c_Steel_Guitar               held   -29.3 ( +0.0) dB  ring   -20.9 ( +0.0) dB  late   -30.4 ( +0.0) dB  peak     1.1 ( +0.0)
n_Humbucker_Clean_3          attack     6.7 ( +0.0) ms  centroid  1301.8 (+33.7) Hz  halo   -45.5 ( +0.7)   -32.3 ( +0.0)   -15.7 ( -0.2) dB  late    -8.6 ( +0.7) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     6.6 ( -0.0) ms  centroid  1559.0 (+109.5) Hz  halo   -41.3 ( +4.6)   -32.2 ( +0.2)   -15.6 ( -0.2) dB  late    -8.0 ( +1.4) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     9.5 ( +3.0) ms  centroid  1744.9 (+170.3) Hz  halo   -40.5 ( +5.4)   -31.7 ( +0.3)   -15.4 ( -0.2) dB  late    -7.6 ( +2.1) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    20.9 ( +0.0) ms  centroid   774.5 ( +0.0) Hz  halo   -37.8 ( +0.0)   -28.0 ( +0.0)   -11.4 ( +0.0) dB  late   -12.7 ( +0.0) dB  peak     0.3 ( +0.0)
n_Nylon_Guitar_6             attack    15.5 ( +0.0) ms  centroid   853.9 ( +0.0) Hz  halo   -37.0 ( +0.0)   -28.9 ( +0.0)   -12.2 ( +0.0) dB  late   -12.9 ( +0.0) dB  peak     0.6 ( +0.0)
n_Nylon_Guitar_9             attack    12.4 ( +0.0) ms  centroid   934.2 ( +0.0) Hz  halo   -37.1 ( +0.0)   -29.8 ( +0.0)   -12.9 ( +0.0) dB  late   -12.9 ( +0.0) dB  peak     0.9 ( +0.0)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2255.9 (+494.7) Hz  halo   -19.5 ( +4.5)   -24.8 ( +3.9)   -18.0 ( -2.7) dB  late    -0.0 ( +5.4) dB  peak     0.3 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2591.1 (+582.5) Hz  halo   -16.1 ( +6.4)   -19.7 ( +3.9)   -17.8 ( -2.5) dB  late     0.7 ( +4.1) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2741.2 (+649.1) Hz  halo   -17.4 ( +8.1)   -19.7 ( +3.9)   -20.5 ( -5.0) dB  late     1.0 ( +3.2) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( +0.0) ms  centroid  1227.2 ( +0.0) Hz  halo   -29.5 ( +0.0)   -29.2 ( +0.0)   -16.4 ( +0.0) dB  late   -15.7 ( +0.0) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_6             attack    10.7 ( +0.0) ms  centroid  1602.1 ( +0.0) Hz  halo   -30.6 ( +0.0)   -29.8 ( +0.0)   -17.1 ( +0.0) dB  late   -15.7 ( +0.0) dB  peak     0.6 ( +0.0)
n_Steel_Guitar_9             attack    10.6 ( +0.0) ms  centroid  1964.0 ( +0.0) Hz  halo   -30.3 ( +0.0)   -29.7 ( +0.0)   -16.8 ( +0.0) dB  late   -15.7 ( +0.0) dB  peak     0.9 ( +0.0)
```

Performances after cycle 9 (the new alt column: bass pitch changes a fourth or fifth apart):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt
Ambient / Arp             10    4.0   100%  0.00 0.00    0%    0%    0.0     9%    75%   83%   0.0  0.0  0.0  0.0  0.0  575.3   1.9   1.6  0.0 0.61   40%
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%
Ambient / Lead            10    1.8    54%  0.00 0.00    0%    0%    0.0    15%    89%    3%   1.2  0.0  0.2  1.4  0.0  178.1   4.0   4.2  4.3 0.29   16%
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.8   1.0   4.6  0.9 0.54   35%
Blues / Bass              20    8.4    84%  0.00 0.00    0%  100%    0.0    10%    48%   45%   0.0  0.0  0.0  0.0  0.0   35.5   0.0   2.1  0.0 0.56   61%
Blues / Chords            20   21.2    75%  3.24 0.00   10%   28%   35.7    18%    57%    0%   0.0  0.0  0.0  0.0  0.0    0.0   2.0   2.1  0.0 0.62   31%
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    1%   3.7  3.9  0.5  2.4  0.0   57.8   2.0   6.2  1.8 0.28   25%
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  419.8   0.5   2.7  0.0 0.29   36%
Country / Bass            15    4.3    92%  0.00 0.00    0%    0%    0.0     9%    73%   23%   0.0  0.0  0.0  2.7  0.0   17.6   0.0   2.7  0.0 0.56   74%
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%
Country / Lead            15    3.6    58%  0.00 0.00    0%   32%    0.0    23%    77%    0%   2.1  3.6  0.3  2.9  0.0   93.1   0.0   4.5  1.6 0.18   18%
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  124.5  -0.1   6.9  1.2 0.47   38%
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   16.6  -3.3   2.9  0.0 0.27    4%
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    5.9    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   19%    0.0    15%    54%    0%   0.2  1.8  0.8  9.0  0.0   23.1  -2.0   5.4  0.8 0.73   24%
Heavy metal / Arp         22    8.0    83%  0.00 0.00    0%  100%    0.0    11%    50%  100%   0.0  0.0  0.0  0.0  0.0   13.3  -3.0   5.0  0.0 0.44   81%
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   17.6  -3.6   5.1  0.0 0.25   29%
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    5.9    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%
Heavy metal / Lead        22    7.4    82%  0.00 0.00    0%   55%    0.0    12%    54%    5%   0.0  0.0  0.0  6.2  0.0   22.9  -3.0   7.5  0.5 0.36   24%
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  190.8  -0.4   4.2  0.6 0.55   34%
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   11.8   0.0   3.2  0.0 0.59    4%
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    5.9     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45   38%
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%
Jazz / Chords             20   12.6    45%  3.00 0.00    0%    0%   35.7     8%    74%   18%   0.0  0.0  0.0  0.0  0.0    0.0   0.6   3.2  0.8 0.40   26%
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.0  -0.2   3.3  0.2 0.64   29%
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   11.0   0.0   2.8  0.0 0.49   64%
Pop / Chords              13   22.3    86%  2.62 0.00   16%    0%   35.7    21%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.51   34%
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28   25%
Punk / Arp                17    8.0    83%  0.00 0.00    0%  100%    0.0    11%    50%  100%   0.0  0.0  0.0  0.0  0.0   12.0  -3.0   2.8  0.0 0.51   84%
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0    10%    50%  100%   0.0  0.0  0.0  0.0  0.0   15.6  -4.0   2.9  0.0 0.41   47%
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    5.9     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%
Punk / Lead               17    7.3    80%  0.00 0.00    0%   22%    0.0    14%    54%    0%   0.1  0.0  0.0  9.1  0.0   29.1  -5.0   5.9  0.8 0.57   15%
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  131.6   1.8   4.6  0.4 0.57   34%
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.1   2.7   3.3  0.0 0.78   26%
Soul / Chords             18   17.2    86%  2.44 0.00   31%    0%    5.9    16%    38%    0%   0.0  0.0  0.0  6.0  0.0    0.0   3.0   3.3  0.0 0.61   46%
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16   17%

ALL / Arp                170    7.7    89%  0.82 0.08    0%   48%    5.7    12%    56%   37%   0.0  0.0  0.0  0.0  0.0  217.7  -0.0   3.9  0.4 0.50   46%
ALL / Bass               175    7.0    87%  0.00 0.00    0%   58%    0.0    10%    57%   39%   0.0  0.0  0.1  0.2  0.1   35.4  -0.8   2.9  0.0 0.48   35%
ALL / Chords             175   17.6    73%  2.91 0.00   14%   30%   20.6    13%    55%   26%   0.0  0.0  0.0  0.6  0.0    0.0  -0.3   3.4  0.2 0.50   48%
ALL / Lead               170    4.5    65%  0.00 0.00    0%   14%    0.0    14%    72%    1%   1.7  1.0  0.3  4.4  0.0   65.6  -0.1   5.6  1.5 0.35   19%
```

Checkpoint: `checkpoints/Checkpoint 2 (cycle 10) - named sounds, mic, strums, country, metal.mp3` (+ timings, 4:31: the eight named sounds, the mic at Tone 0 and 1, then before/after pairs), `checkpoints/ledger-cycle10.md`.

Track A: A1 amps, A2 cabinet mic, A3 named sounds built; A4 next. Style cycles so far: Soul 1, House 1, Hard rock 1, Heavy metal 1, Country 1 (+ the strum class for Country, Pop, Jazz, Blues chords); Punk, Blues, Jazz, Pop, Ambient 0.

### Worst ten, rebuilt

1. (A) [cycle 11: built] Track A4, velocity is the pick: steel brightness moves 8.1 st from v .3 to .9 (target 2 to 4), the humbucker's attack is 6.6 ms flat at v .3 and .6 (target 2 to 6), and the acoustics sit 7.5 to 9.6 st under the recordings at 50 ms on the preset bench: the pick's depth, slip and angle should set the attack, not a gain.
2. (B) Pop chords: the two-bar repeat, the open-string share and the velocity rise across 8 bars are unmeasured (Pop has had no cycle).
3. (B) Heavy metal and Punk picking end spread 12 to 13 ms (target above 15); their arps and basses repeat 100 % of bars with no last-bar change (Punk has had no cycle).
4. (B) Blues: the swing (1.6 to 2.2) and the turnaround in the last two bars are unmeasured (no cycle yet).
5. (B) Jazz: lead landings on chord tones (70 %) unmeasured; chord pushes read 0.6 ms against 2 to 10 ms early (no cycle yet).
6. (A) Track A5, player noises: the pick scrape on fast downstrokes, fret buzz at hard velocity and the squeak on a shift are unmeasured against recordings.
7. (B) Ambient leads sound 54 % of the time against the style's 85 % or more.
8. (B) Hard rock and Punk leads carry 9 hammer-ons per 8 bars; a punk riff has few.
9. (A) 52 of 208 Guitars presets reach the 1.5 ceiling with a three-note chord at v 1.
10. (A) Tracks A6 (twelve-string pairs, parlour, Tone as string age), A7 (double tracking) and A8 (drop D, DADGAD) not started.

Plan: cycle 11 (A) worst 1, 12 (B) worst 2, 13 (A) worst 6, 14 (B) worst 3, 15 review; then Blues, Jazz, Ambient, the second cycles of each style, A8 and A6 between them.
| 11 | A | Worst 1 (track A4: velocity is the pick) | `GuitarPluck::of`: the pick's corner follows velocity as (.45 + .9 v)^.6 (was linear, a 1.9x sweep from v .3 to 1, now 1.46x) and the stroke's patch corner as 7000 * 2^((2.6 - 1.6 Pick)(v - .7)) (was 2^(3 (v - .7)) for every pluck: a fingertip's patch grows with force far more than a pick's, so a finger keeps a wide swing and a pick gets the recorded one); both unchanged at v .7, where the bench scores. `Guitar.h` rise: a pick 4 + 12 (1 - v) ms (was 10 + 10), a finger 14 + 24 (1 - v) (was 20 + 17), a muted stroke 3 + 6 (1 - v), electrics x.6 (was .85). First tune (.65 + .45 v, 1.6 flat) measured and thrown out: it darkened the nylon at v .7 (score 20.77 -> 21.18, past the .3 guard) and failed the test's soft-to-loud brightness. The test's ask is now the recorded one: a loud note at least a semitone (1.06x centroid, banjo 1.03x) brighter than a soft one, where it asked 1.1x / 1.05x from 1.12 round 5. Move: steel brightness v .3 -> .9 from 8.1 st to 2 to 4; electrics' attack to 90 % 2 to 6 ms; steel pick 5 to 11 ms varying with velocity | Probe: Steel Guitar centroid 1459 / 1672 / 1865 Hz at v .3 / .6 / .9 = 4.1 st (was 8.1); Humbucker Clean 1435 / 1583 / 1704 = 2.9 st (5.0); Nylon 817 / 862 / 905 = 1.8 st (3.2); Overdriven Lead 2.1 st (3.4). Attack to 90 %: Steel 10.8 / 10.7 / 4.5 ms (was 10.7 flat), Humbucker 6.7 / 3.5 / 3.4 (6.6 flat), Nylon 15.5 / 15.5 / 9.3 (21 / 15.5 / 12.4), Overdriven Lead 2.6 / 2.5 / 1.6. Soft attacks still sit where the body's build-up puts the peak. Guards: scores Nylon 20.82 (+.05), Steel 17.91 (-.11), Single Coil 20.29 (+.03), Jazz 16.31, Banjo 19.68 (-.13); probe chords and parts within .7 dB; Lo-fi Guitar's peak reached 1.41 at full velocity in the preset test, its trim went 10.5 -> 9.5 dB by hand; presets at the ceiling 53 of 208 (52); EngineTest 0 failed, Mac shim 0 failed | yes | 8494ee5 |
| 12 | B | Worst 2 (Pop chords: the two-bar repeat, the open-string share and the rise across the phrase were unmeasured) | `perfmeas_113` gained three columns: rep2 (a bar equal to the bar two back, shape-aware, phrases of 4 bars or more), open (open strings among the sounded notes) and rise (the last bar's mean velocity over the first bar's). Measured before: Pop chords rep2 50 %, which is the ceiling for a four-bar phrase whose last bar changes (bar 3 equals bar 1 in every four-bar phrase), so the two-bar repeat was already there; open 38 %; rise -1 %. `perf_112.py`: a `pop` voicing kind (60 % of the Pop chord phrases): `ringing_top` keeps the top two strings open through the changes where the open note is a chord tone or a colour (2, 4, 6, b7, 7); a major chord may lose its third to it (pop's sus2 and sus4), a minor chord keeps it; still the top four strings, the bass has the rest. `Perf.lift`: a pop strummer builds across the phrase, .92 in the first bar to 1.04 in the last (phrases of 4 bars; 2-bar phrases loop and keep their level). Move: open 38 -> 60 %, rise -1 -> +10 to +20 % | Pop chords: open 64 % (38), rise +12 % on the four-bar phrases (range -10 to +25; +6 over all 13 phrases), rep2 50 % (the ceiling), strings per hit 2.63 (2.62), full chords 0, notes per bar 21.1 (22.3). Other styles unchanged (same csv rows). Guards: probe Pop Chords RMS +0.7 dB, wav peak identical (.749), last-first level 1.6 dB (3.1: the lift is in the writing, the probe's bar swing fell 4.8 -> 2.7 dB); library 690 performances, 1,800 phrases; EngineTest 0 failed, Mac shim 0 failed | yes | f340842 |
| 13 | A | Worst 6 (track A5, player noises: the pick scrape, the fret buzz at hard velocity and the squeak were unmeasured) | `GuitarHuman.h`: (1) the fret buzz was a lowpassed one-sample impulse at twice the string's rate, measured 70 dB under the note's peak (inaudible); every slap now kicks a short clack (a resonator at 2.6 to 4.2 kHz, .7 to .9 ms), and a hard hit on a low wound string (velocity above .8, note under 50, the string not muted) slaps a fret one time in three to five at full force, the rattle fading over .06 to .12 s. (2) The pick scrape: a fast down stroke (six strings in under 16 ms: punk, rock, funk) with a pick on a wound string rakes the winding over the few ms the pick drags, a noise band at 3 to 4.5 kHz before the string lets go; the stroke's sweep travels from the synth to the string (`ModelIn::sweep`, `Voice::strumAt`, both strum paths). (3) The squeak's fall .07 -> .11 s: the FluidR3 fret-noise recordings stay above -20 dB for 210 to 310 ms (longer at the low keys), centroid 1.9 to 2.8 kHz (the engine's chirp sweeps 1.5 to 3 kHz). Bench `dev/bench/noises_113.cpp` (the hand alone against the bare string's peak, and chords through the synth). Move: the buzz from -70 dB (never heard) to about -30 dB on hard low notes; a scrape on fast down strokes, about -28 dB | Steel Guitar, Human .35: hard hits slap a fret 19 of 100 at v .9 (rattle -35 dB under the bare string's peak), 40 of 100 at v 1 (-28 dB), none at v .8 and under; the scrape -28.5 dB under the string's peak over its first 8 ms (click muted); through the synth a 7 ms strum's first 25 ms gain +1.0 dB in the 2.5 to 6 kHz band against Human 0, a 52 ms strum -1.1 (no scrape). Guards: scores unchanged (Nylon 20.82, Steel 17.91, Single Coil 20.29, Jazz 16.31, Banjo 19.68: the bench plays v .7, under the buzz); probe notes and chords identical, parts within .3 dB (Hard rock chords crest +.3, Punk chords -1.1: the scrapes); CPU idle Steel 7.7 (7.7), Twelve-String 11.4 (11.1), Single Coil 7.8 (7.7) %; ceiling 53 of 208 (53); EngineTest 0 failed, Mac shim 0 failed | yes | 31132e1 |
| 14 | B | Worst 6 (Heavy metal and Punk picking end spread 12 to 13 ms, target above 15; their arps and basses repeat 100 % of bars with no last-bar change) | `Chops.h` end rules: a palm-muted note is under a hand whose pressure differs hit to hit, so a chug plucked again in place dies 4 to 70 ms before the next pick (12 to 35 for an open finger) and a chug let go on its own moves -45 to +45 ms (-20 to +20); both times the Human amount, as before. `perf_112.py`: the metal and punk riff's last beat turns around (the root rings open for the beat, or in the climbing pattern the run climbs the chord unmuted); the punk bass jumps to the octave on the last beat of the phrase (metal and hard rock had their fills, punk had none). Move: end spread 12 to 13 -> above 15 ms; identical bars under 100 % with a last-bar change | Heavy metal arp end spread 13.3 -> 26.4 ms, Punk arp 12.0 -> 25.1, metal bass 17.5 -> 24.2, punk bass 15.6 -> 23.1 (Pop and House basses, palm-muted eighths too, 11 -> 21 and 26; Country bass 17.6, no palm, unchanged); identical bars: metal arp 100 -> 90 % (the last bar), punk arp 100 -> 70, punk bass 100 -> 57; notes per bar 8.0 -> 7.9. 210 of 690 performances measure differently (the end rule reaches every palm-muted style), the library's own text changed for 36 metal and punk phrases. Guards: probe parts within .2 dB RMS, peaks unchanged; EngineTest 0 failed (194), Mac shim 0 failed | yes | 96e6990 |
| 16 | A | Worst 1 (the bench scores have moved 0.1 in fourteen cycles) | `dev/bench/guitar_fit.py` (coordinate descent on a kind's constants against the recordings, 1.12) pointed at `GuitarString.h`, where the kind table lives since Stage 1; three rounds each for the banjo (kind 9) and the single coil (kind 4), the level and the open strings left alone. Banjo: partials fade faster above 9,620 Hz (5,825), the slow swing's share .273 (.21), the pick's corner 6,740 (4,450), plucked at .109 of the length (.1), the body's high-pass 49 Hz (70), the head's resonances 7.5 / 3 / -3.7 / -1.2 / +2 dB (8.1 / 5 / -1.7 / -.1 / 0). Single coil: the fade halves every 29.9 st (23), the slow swing .062 (.106) fading over 2.73 s (3.9), the pick's corner 5,200 (4,000), radiates better above 266 Hz (319), the pickup's resonance 4,085 Hz Q 2.18 at 9.2 dB (Q 2, 8.1). Move: Banjo 19.68 -> about 18.5, Single Coil 20.29 -> about 20 | Banjo 19.68 -> 18.21 (partials 8.1 -> 7.4, attack 7.9 -> 7.5, noise 10.3 -> 9.8, brightness 9.2 -> 8.3); Single Coil 20.29 -> 19.96 (brightness 7.1 -> 6.7, the rest within .1); Nylon 20.82, Steel 17.91, Jazz 16.31 unchanged. Guards: 59 presets on those two kinds moved within 1.7 dB RMS (Clean Delay Lead -1.7, Slide Guitar -1.5, the rest within 1.1), Electric Dead Notes' peak at full velocity 1.45 -> 1.46, its trim lowered 6.56 -> 6.3 dB by hand (ceiling 53 of 208); the probe's notes and chords (steel, nylon, humbucker) identical; EngineTest 0 failed (the banjo brighter check holds), Mac shim 0 failed | yes | 9fb6ca8, 7211ed9 |
| 17 | B | Worst 2 (Blues has had no cycle: the swing and the turnaround unmeasured) | Measured: the engine plays every second eighth sw/100 of a third of the grid late (`Chops.h`), so the long eighth over the short one is (3 + 2 sw/100) / (3 - 2 sw/100): the Blues sub's 62 made 2.41, past a triplet (2.0); real shuffles run 1.6 to 2.2. `chops_112.py`: Blues swing 62 -> 45 (1.86; every Blues phrase, the piano ones too). `perf_112.py`: in a phrase of four bars or more the chords' second-last bar is the walk-down (the chord's root falls a fret a beat on the B string, root, major seventh, seventh, sixth, over the thumb's bass, the high E answering between the beats) and the last bar's shuffle stops on beat four with a muted pickup on the and; the bass walks the same four notes a beat each (from the octave on the string two up when the root sits under fret 3) and stops on four; a half-bar chord carries the walk on by bar number. `perfmeas_113` gained swng (the ratio from the phrase's swing) and turn (a chromatic walk-down of three notes or more in the second-last bar, phrases of four bars or more). Move: swing 2.41 -> 1.6 to 2.2; a turnaround in the last two bars | Blues swing 1.86 (2.41); turnaround in 93 % of the four-bar-and-longer Blues chord and bass phrases (0): the one left has its last two bars on half-bar chords of two beats each (the walk needs a beat per note). Blues bass identical bars 45 -> 27 %, notes per bar 8.4 -> 7.7; chords 21.2 -> 20.2; the arp and the lead untouched. Guards: Jazz (swing 58, ratio 2.26) and every other style's rows unchanged; probe parts within .2 dB (Blues), lead rows within .5 (the pass's dice); EngineTest 0 failed, Mac shim 0 failed | yes | 972152c |
| 18 | A | Worst 4 (track A6, acoustic detail: the twelve-string's pairs, the parlour, Tone as string age) | `Guitar.h`: (1) each pair of a twelve-string or mandolin course is tuned its own way, 3 to 8 cents by string from a hash (the octave strings a shade sharp, the unison pairs either way; it was 4 and 5 cents for every string), and the stroke reaches the pair's second string 1 to 3 ms after the first (1.5 and 2 ms fixed): the thin octave string sits above its partner, so it goes first on a down stroke and last on an up stroke (`ModelIn::sweep` from cycle 13; `Modes::shiftStart` holds the main string back). (2) On the electrics, Tone is the strings' age too: the frequency above which partials fade faster moves 2^(3 (Tone - default)), so old strings (Tone down) lose their treble fast and new ones (Tone up) ring bright for longer; at each model's default Tone (.7 single coil, .6 humbucker, .4 jazz) the strings are as fitted (a first version centred on .5 moved the jazz box's score 16.31 -> 16.51 and was replaced). (3) The parlour's small box: its 520 and 800 Hz modes +1.5 dB, nothing below 75 Hz (60). Move: pairs with their own detune and order; a string-age sweep on Tone; the parlour's mids audible | Treble (2 to 6 kHz) drop from .1 to .5 s, bare model: Humbucker Tone .1 / .5 / .9 = 9.2 / 5.8 / 5.1 dB (5.8 at every Tone before), Single Coil 9.5 / 6.3 / 5.6 (6.2 flat), Jazz 12.1 / 5.4 / 3.9. Parlour: second harmonic 0 dB under the first (-3), third +7 (+5), centroid 741 Hz (738; the steel 658 with -3 / -3). Twelve-string: the high-string pairs read 7.4 and 11 cents apart from a 2.4 s window (5.5 and under the bin before; the low strings' 3 to 5 cents sit under the window's .42 Hz bins: by construction). Guards: scores Single Coil 19.96, Jazz 16.31, Nylon 20.82, Banjo 18.21 (unchanged); probe notes identical, Jazz Box Ballad's ring +.2 dB; 65 twelve-string, mandolin and electric presets moved within 1.2 dB RMS; trims lowered by hand where the pairs now peak higher: Twelve String .8 -> -1.2 dB, Twelve String Wash .3 -> -1.9 (peak 1.36 -> 1.48 -> 1.41), Jungle Guitar Chop 3.68 -> 3.28 (1.45 -> 1.46 -> 1.44); ceiling 53 of 208; CPU the same partial count; EngineTest 0 failed, Mac shim 0 failed | yes | f33ef7c |
| 19 | B | Worst 3 (Jazz has had no cycle: chord pushes average +0.6 ms, the lead's landings unmeasured) | `perf_112.py` strums: a comper's figures chosen per two-bar pattern of the section: four to the bar with a breath on 3 now and then, 2 and 4 leaning in 3 ms early (they were 2 ms late); the Charleston (the one held, the and of two short and 5 ms early, a pickup on the and of four); hits on the and of one and on four with the chord ringing between; the anticipation of the next chord 6 ms early (4). `melody` counts its landings (the held note that ends a phrase) on chord tones per style and `chops_112.py` prints it with the library. Move: Jazz chord pushes +0.6 -> 2 to 10 ms early; landings on chord tones measured against 70 % | Jazz chords: pushes -3.1 ms (+0.6), notes per bar 9.0 (12.6), sounding 46 % (45), strings per hit 3.0, identical bars 10 % (18), two-bar repeat 62 % (60). Lead landings on chord tones: Jazz 100 %, Blues 93, Country 96, every other style 100 (the writer pulls a landing to the nearest chord tone in the box; the misses are the blues' and country's scale notes with no chord tone within reach). Guards: every other style's rows unchanged; probe Jazz Chords RMS -0.7 dB (the sparser figures), peak unchanged; Pop Arp -1.6 dB is cycle 18's Twelve String trim; EngineTest 0 failed, Mac shim 0 failed | yes | a89d3a4 |
| 21 | A | Worst 1 (track A8: drop D and DADGAD unbuilt) | A `Tuning` parameter appended to `enum Param` (Standard, Drop D, DADGAD; `kTuningOffsets` in Params.h), shown as a selector on the instrument panel for the six-string guitars, hint in Hints.h. `Guitar::openOf(K, s, tuning)` gives each string its open pitch; the model frets a note from the tuned string (Guitar.h), `stringFor` picks strings by it, `ModelIn::tuning` carries it from the patch. The keyboard chord voicer (Synth::strumAssign) voices in the tuning, so a D chord gets the open low D and A. Performances keep their written pitches (the model refrets them); the capo rule in `buildChopPass` lets a lowered string reach two frets under the nut and moves a note that would fall under its own nut onto a lowered string that has the pitch (or its octave), a muted hit anywhere, else the whole phrase goes up the octave as before: a riff in D sits on the low D. Two presets by `tools/tunings_113.py`: Drop D Chug (humbucker, palm, lead amp) and DADGAD Drone (steel, open, chamber); tags and character tables regenerated (`tags_15.py` now imports it and knows the guitar models). Move: a metal riff in D reaches D2 in drop D; a strummed D chord in DADGAD has its low D; standard tuning unchanged | Granite Chords in D: lowest note D3 (50) standard, D2 (38) in drop D and DADGAD; the riff's D2 band (65 to 82 Hz) -39.7 -> -29.1 dB of all under 2 kHz, D3 band -16.2 -> -17.7. A D chord from the keys with Strum .4: D2 band -41.0 standard, -37.2 drop D, -35.4 DADGAD (the test's 73 Hz level: DADGAD 35 dB over standard). Over the 690 performances, in drop D: key D 91 phrases sit an octave lower than in standard, 167 move a note, 188 ring the low open D; Eb 92 / 166 / 20; E 68 / 114 / 103; F to Ab 71 to 117 lower; C, Db, A, Bb, B unchanged. DADGAD: D 250 / 407 / 426; E 163 / 285 / 228. Guards: the probe's 46 files byte for byte the same as cycle 20 in standard tuning; EngineTest 0 failed with a new tunings check (Granite Chords in D lowest 50 vs 38, standard pass identical, DADGAD low D), Mac shim 0 failed; ceiling 53 (the two presets peak .37 and 1.12); no new DSP, CPU unchanged; presets 1,263 | yes | 73b43aa |
| 22 | B | Worst 2 (Ambient: the lead sounds 54 % of the time, target 85 or more; the arp plays 4.0 notes a bar, target under 3) | `perf_112.py`: the 'slow' lead rhythms are long notes running into each other (two halves, a dotted whole, a whole, a quarter into a dotted half), an ambient landing is held through its bar and decays into the next phrase, and the line takes no breath before a phrase (the last note still ringing is the breath); the climax of a four-bar-or-longer line lands on a twelfth-fret natural harmonic when an open string has the note (budget one per line). The ambient arp is two or three notes a bar in a lilt (1, the and of 2, the and of 3; then 1 and 3), each string ringing until used again, and the phrase's last bar is one bass note and a harmonic chime (the twelfth or seventh fret of the highest string whose harmonic is a chord tone). Move: lead sounding 54 -> 85 or more; arp 4.0 -> under 3 notes a bar | Ambient lead: sounding 54 -> 88 %, notes a bar 1.8 -> 1.4, harmonics 0 -> .4 per 8 bars, identical bars 3 -> 27 % (long held bars repeat; an ambient line may), landings on chord tones 100 %. Ambient arp: 4.0 -> 2.7 notes a bar, harmonics 0 -> 1.4 per 8 bars, identical bars 83 -> 17 %, two-bar repeat 57 -> 50 %. Every other style's row unchanged (0 of 680 csv rows differ). Guards: probe Ambient Arp RMS -1.8 dB, Lead -2.0 dB (fewer notes), peaks unchanged, every other probe file byte for byte the same; EngineTest 0 failed, Mac shim 0 failed | yes | 7ce4327 |
| 23 | A | Worst 3 (the nylon's attack 11.5 and partials 9.9, the steel's brightness 8.7: neither fitted since 1.12) | `dev/bench/guitar_fit.py` three rounds each against the FluidR3 nylon and steel (the fit bench rebuilt from the current table first). Nylon: tau 1.17 -> 1.52, fd 4300 -> 7100, aft .2 -> .14, aftTau 4.45 -> 3.72, pick 2080 -> 3440 Hz, radiation 234 -> 195 Hz, body 420 Hz -1.7 -> -4.8 dB, 1050 Hz -.7 -> -4.4 dB. Steel: tau 1.55 -> 2.02, per 27.6 -> 19.3, fd 7400 -> 11200, aft .2 -> .117, pick 8670 -> 14300 Hz, hp 29.4 -> 38.2 Hz, radiation 526 -> 797 Hz, body 195 Hz 8.1 -> 9.2, 430 Hz .9 -> -2.2, 650 Hz -1.1 -> -3.1, 1750 Hz -7.3 -> -8.4, 3500 Hz 4.6 -> 6.6 dB. The levels then brought back (nylon 1.25 -> 1.11, steel 1.26 -> 1.05) so the finished presets keep their loudness. Move: nylon score 20.82 and steel 17.91 down by .3 or more | Nylon 20.82 -> 18.26 (partials 9.9 -> 9.0, attack 11.5 -> 9.8, brightness 7.5 -> 5.9), steel 17.91 -> 16.29 (partials 8.2 -> 7.7, brightness 8.7 -> 6.2). Single notes: nylon centroid +86 to +207 Hz, steel +430 to +580 Hz; chords ring longer (steel chord 2 s after the strum +8 dB, nylon +9 dB; the decay times the recordings asked for). Presets: Country chords +.7 dB, House arp +.1, Pop chords -.4 (within the trims), Blues chords still 1.5; ceiling 53 -> 49 (Nylon and Saws, Fingerstyle Nylon, Steel Harmonics, Progressive Guitar Pluck, Nylon Waltz off it; Nylon Harmonics onto it). CPU: nylon 6.9 -> 7.6 % (+10 %, the fd that keeps the highs ringing; tau makes no difference), steel 7.8 -> 8.2 (+5 %). EngineTest 0 failed, Mac shim 0 failed | yes | 117813c |
| 24 | B | Worst 4 (Hard rock and Punk leads 9 hammer-ons per 8 bars; Soul chords 6.0 hammers, target 2 to 4; House chords' stagger 5.9 ms, target 7 to 15) | `perf_112.py`: a riff lead's hammer-ons are a flourish within a budget (three per eight bars, chance .35 where two close notes meet on a string); the soul player's hammered decoration is one or two in eight bars, decided by the first section's dice (none in most two-bar phrases). `Synth.h` strum class 1 (the fast stroke) 7 -> 9 ms across six strings, 7.7 ms at Strum .35: a real fast downstroke (punk 5 to 12, house 7 to 15); `perfmeas_113.cpp` kStag[1] follows. Move: riff leads' hammer-ons to 2 to 4 per 8 bars, Soul chord hammers to 2 to 4, House stagger into 7 to 15 ms | Hammer-ons per 8 bars: Hard rock lead 9.0 -> 3.2, Punk lead 9.1 -> 2.9, Heavy metal lead 6.2 -> 2.7; Soul chords 6.0 -> 2.9 (chk 31 -> 34 %). Stagger at Strum .35: House 5.9 -> 7.7 ms, Punk 5.9 -> 7.7 (5 to 12), Heavy metal and Hard rock 7.7, Soul 7.7. 145 of 690 rows change (the class-1 chord styles and the riff leads), none else. Guards: probe Hard rock lead RMS -.6 dB, Heavy metal lead +.4, House chords peak 1.2 (-.1), no peak crossing 1.45; EngineTest 0 failed, Mac shim 0 failed; no CPU change | yes | 72ac8ed |
| 26 | B | Worst 1 (Country's second cycle: the bass alternates root and fifth 74 %, target 80; double stops unwritten and unmeasured) | `perf_112.py`: the country bass walks up into the next chord in a quarter of the fills instead of half (the alternation is the style); the country lead plays double stops, a third or a sixth on a string up to two away, above or below, on landings and strong beats (a landing's partner a chord tone), three per eight bars within the box the hand is in, struck together a touch softer. `perfmeas_113.cpp` gets a `dbl` column: two picked strings at once, per 8 bars. Move: Country bass alternation to 80 %; double stops in every country lead | Country bass: alternation 74 -> 80 %, fills' hammers 2.7 -> 1.2 per 8 bars. Country lead: double stops 0 -> 3.5 per 8 bars, every one of the 15 leads has one; notes a bar 3.6 -> 4.1, sounding 58 % as before, vibrato 2.1 -> 3.5 (the partner note shakes with the held one). 20 rows change (15 Country leads, 5 Country basses), none else. Guards: probe Country lead RMS -.8 dB, peak .7 (+.2); EngineTest 0 failed, Mac shim 0 failed | yes | c9dcaee |
| 27 | A | Worst 2 (Single Coil 19.96; the driven presets' sustain against the amped recordings unmeasured) | Single coil refit: three rounds of `guitar_fit.py` move the score 19.96 -> 19.87 only (aft, radHz), under the tolerance, not applied. `ampcmp.py` against the recordings: the Lead and Crunch presets' sustain centroid falls 6 st under the overdriven and distortion recordings at .4 s, and the halo collapses from -15 to -25 dB between .4 and 1.6 s where the recordings hold -11 to -14. Band energies over time: the recordings hold their level (-28.6 -> -29.9 dB over 1.5 s at A4) and their 2.5-5 kHz bite, ours fade 6-11 dB and lose the top: the amps' gain is too low to keep a decaying string in the clipping region (a real amp has 40-60 dB). `Effects.h` kAmps: Crunch gain 3.5 -> 10.5, Lead 8 -> 24 (the drive span, tone stack, sag and cabinet unchanged). Metal Rhythm's Mute .6 -> .35 (its palm mute belongs to the player; the performances' palm flags still mute), Crunch Rhythm drive .59 -> .8 and Tone .65 -> .75, Overdriven Single Coil Tone .5 -> .4, the 21 amp presets re-levelled (`finish_14.py --level`). Move: the Lead presets' sustain centroid within 1.5 st of the recordings, Crunch Rhythm within 3 | Sustain centroid vs the recording (attack, .4 s): British Crunch +1.8/-2.2 -> +2.2/-0.7 st, Stacked Lead +0.2/-0.2 -> +0.4/+0.7, Overdriven Lead +1.8/-1.4 -> +2.1/-0.6, Crunch Rhythm -0.1/-6.1 -> +1.8/-1.9, Metal Rhythm +2.3/-5.8 -> +3.0/+3.2, Overdriven Single Coil +2.7/+0.4 -> +2.9/+2.0. Halo (.15-.4, .4-.8, .8-1.6 s): British Crunch -12.7/-15.1/-18.5 -> -12.1/-12.8/-14.3 (real -10.7/-11.5/-11.4), Metal Rhythm -15.3/-24.5/-22.9 -> -11.0/-11.0/-12.0 (real -12.2/-12.0/-14.5), Crunch Rhythm -17.0/-21.5/-23.8 -> -12.9/-14.5/-17.4. Guards: probe peak ceiling 49 as before, probe set identical but Hard rock, Heavy metal and Punk chords within .9 dB RMS (peaks .4-.5), no peak crossing 1.45; CPU unchanged (gain is a multiply); EngineTest 0 failed, Mac shim 0 failed | yes | 76b58b8 |
| 28 | B | Worst 3 (Blues' second cycle: the lead bends .6 a phrase, target 1 to 2 on chord tones; where they land was unmeasured) | `perf_112.py`: a blues bend only lands on a chord tone of the chord sounding at the note (the b3 to 3, 4 to 5 and b7 to root bends of the style), its budget 3 -> 7 per 8 bars with the cap of two a phrase kept and the chance per eligible note .5/.75 -> .7/.9 (climax); `BENDON` counts bends landing on chord tones per style and `chops_112.py` prints it (Country 52 %, Hard rock 66 %, Soul 100 %: candidates for their next cycles). Move: Blues lead bends to 1 to 2 a phrase, all on chord tones | Blues lead: bends 3.9 -> 6.2 per 8 bars at 6.2 phrases per 8 bars (1.0 a phrase), 62 of 62 on chord tones; vibrato 3.9 -> 3.0 (the budget of three now shared with the bends that shake at the top), hammer-ons 2.4 -> 2.5, sounding 60 % as before, end spread 57 -> 70 ms. 19 library lines (20 Blues leads) change, no other style. Guards: probe Blues lead RMS -.5 dB, peak .4; EngineTest 0 failed, Mac shim 0 failed | yes | 0061d93 |
| 29 | A | Worst 4 and 8 (Track A7, double tracking, undecided; 49 of 210 presets at the 1.5 ceiling) | A7 decided against: a second take with its own humanizer is a whole voice (`/tmp/models cpu`: Nylon 7.4, Humbucker 7.5, Steel 8.7 % of a core for 16 notes), twice the half-a-voice rule of the prompt, and the cheap alternative (a delayed, detuned copy on the other side) is a stereo widener that collapses in mono, not a second player; two instances with Human up give the real thing in the host. The ceiling measured by velocity (`gpeaks` with VEL): 49 presets at v 1, 30 at .9, 16 at .8, 9 at .7: the top of the force curve on a three-string hit, which the soft hold shaves by a decibel or two; the target (under a quarter) is met and the force curve stays. One outlier found: the Baritone Guitar at -7.7 dB RMS with the hold working at every velocity (-12.5 dB at v .5), 3 to 5 dB above every other bass (the level pass had measured it in its quiet register, trim 8.4). Trim 1.5 by hand like the Fingered Electric Bass (not through `finish_14`, which would raise it again). The muted basses' thumps (Palm Mute Bass, Muted Electric Bass at -20 dB RMS, peak 1.46 at v .7) were tried 2.5 dB lower and put back: the thump is a transient the hold is for, and the level pass is right about their loudness. Move: the Baritone within 2 dB of the other basses, under the ceiling | Baritone Guitar RMS at v .5/.7/.9/1: -12.5/-10.3/-8.1/-7.7 -> -19.0/-16.0/-12.7/-11.8 dB (Fingered Electric Bass -16.7/-13.7/-11.5/-10.6), peak 1.48/1.50/1.50/1.50 -> .89/1.32/1.46/1.44. Ceiling count 49 -> 48. Guards: probe set byte-identical; EngineTest 0 failed, Mac shim 0 failed. CI: 76b58b8 and 0061d93 were pushed together with their [skip ci] ledger commits and got no run; this commit was pushed alone and its run covers cycles 27 to 29 | yes | 5cdd602 |
| 31 | B | Worst 1 (Jazz's second cycle: the arp p i m a at 8.0 even notes a bar, identical bars 45 %, velocity spread 9 %) | `perf_112.py` picking, Jazz branch rewritten as a comper's fingerstyle: four figures (the thumb on 1 and 3 with the fingers pinching the top two strings on the and of 2 and the and of 4; a p i m a roll over beats 1 and 2 then a pinch on the and of 3; a broken figure with the thumb's alternating bass and a three-string pinch on 4; the last bar the thumb and one pinch, held), the figure chosen per two bars from the phrase's pattern with a change in every fourth bar; the alternating bass takes `alt_bass`'s own fret (its fifth may sit on a string the shape leaves open); the thumb .66 to .84, the fingers .48 to .70, a pinch's strings a touch apart (push 1, 3, 5 ms) with the top string louder. Soul's p i m a pattern untouched. Move: Jazz arp identical bars under 30 %, notes a bar under 7, velocity spread over 12 % | Jazz arp: notes a bar 8.0 -> 6.4, identical bars 45 -> 19 %, velocity spread 9 -> 13 %, two-string pinches 0 -> 10.1 per 8 bars, sounding 100 % as before, empty sixteenths 50 -> 70 %, end spread 202 -> 329 ms. 20 library lines (the 20 Jazz arps) change, no other style or role. Guards: probe Jazz arp RMS -1.5 dB, peak .4, crest +1.6 dB; EngineTest 0 failed, Mac shim 0 failed | yes | 4dfd0c9 |
| 32 | A | Worst 4 (the acoustic presets 6 to 8 st darker than the recordings at the attack on the preset bench) | `ampcmp.py` with overrides: Cutoff 20000 and FKey 0 change nothing (the presets' filters are open), Body .3 moves the twelve-string 1.3 st; Pick is the lever for the nylon (Nylon Guitar at Pick .3 -6.3 st, .45 -3.7, .5 -2.1, .6 -1.2, .8 +1.0) and does nothing for the steel (Pick .6 to .9 -6.4 to -5.9 st; Position .7 brightens its sustain past the recording, +0.8, and leaves the attack at -5.4): the steel's attack is the model's, and the bare model's `attack` part (8.1) says the same; logged for a model cycle. `Presets.h`: ten nylon presets whose names promise no fingers get nails, Pick .3 -> .5 Nylon Guitar, .3 -> .45 Nylon Low Strings, Muted Nylon, Nylon Bossa, .25 -> .45 Classical Hall Nylon, .3 -> .4 Nylon Cloud, Nylon Reverb Wash, Chillout Nylon Arp, .25 -> .4 Nylon Waltz, .4 -> .5 Nylon Arp (Fingerstyle, Fingerpicked, Warm Nylon Close, Nylon Over The Neck, Cinematic, the lo-fi and harmonic rows keep their fingertips). A `finish_14.py --level` pass on the ten was REJECTED: it set their trims 4 to 10 dB lower (Nylon Guitar 6.7 -> -2.5), which put them 9 dB under their siblings on the chord bench and the probe (Studio Nylon, levelled by that tool in cycle 8, already sits there: -25.3 dB RMS against -15 to -17 for the other nylons; the tool's single note at v .78 over .45 s and the chord bench disagree on nylons since the cycle 23 body modes); the trims went back by hand, and the Nylon Guitar's 6.7 -> 4.2 keeps its probe chord under the hold with the nail (peak 1.3 -> 1.5 at 6.7, 1.4 at 4.2). Move: Nylon Guitar within 3 st at the attack and 1 st in the sustain | Nylon Guitar vs the nylon recording: attack centroid -6.3 -> -2.7 st, sustain -2.9 -> 0.0 st; halo within a decibel as before. Probe n_Nylon_Guitar centroid +190 to +250 Hz at the three velocities, attack times 13.7 to 19.2 ms (nails strike faster at v .9, -3.9 ms), peaks under 1; c_Nylon_Guitar peak 1.3 -> 1.4, held -2.7 dB (the trim); House and Soul arps (nylon presets) -2.5 dB. Ceiling count 48 -> 45. Guards: no peak over 1.45; EngineTest 0 failed, Mac shim 0 failed. Open: the level tool's nylon reading (Studio Nylon 8 dB under Nylon Guitar on the chord bench) | yes | 86a019f |
| 33 | B | Worst 3 (Pop's second cycle: the lead never bends, the chords' two-bar repeat 50 %) | `perf_112.py`: a pop lead of four bars or more keeps one bend (the budget of one per eight bars rounded to none in four-bar leads; seven of the twelve Pop leads are four bars) and, like the blues since cycle 28, it lands on a chord tone. The chords' repeat: `perfmeas_113.cpp` gets `rep2r`, the two-bar repeat by rhythm and stroke alone without the chord shape, to see whether the 50 % was the measure counting shapes. It is not: rep2r reads 50 % too, because every Pop chord phrase is four bars, so one of its two comparisons is bar 4 against bar 2 and bar 4 carries the deliberate change of the last bar (the `rb` seed takes +1 there); the two-bar pattern itself repeats in bar 3 (Country's longer phrases read 80 %, Jazz 69 % by rhythm against 62 % by shape). Left as designed: a pop strummer plays a two-bar pattern and changes the last bar of the four. Move: Pop lead bends from 0 to about one a four-bar lead, all on chord tones | Pop lead: bends 0 -> 1.2 per 8 bars (one in each four-bar lead, 7 of 7 on chord tones), vibrato 2.7 -> 2.5, hammer-ons 2.0 -> 1.7, sounding 59 -> 58 %, end spread 143 -> 120 ms; 7 library lines change, no other style. Pop chords unchanged (rep2 50 %, rep2r 50 %, open strings 64 %, rise +6 %). Guards: probe Pop lead RMS and peak unchanged; EngineTest 0 failed, Mac shim 0 failed | yes | 8cda3da |
| 34 | A | Worst 6 (Twelve-String 11.7 to 12.7 % of a core against the 12 % line) | Where the modes go: a string is up to 40 partials and the first 20 each carry a second mode a few tenths of a hertz beside them (the slow swell, `aft`); a twelve-string course is two such strings, so about 160 modes a course. `GuitarString.h` `course()` takes a `swing` flag and the pair's second string (`Guitar.h`, unison and octave) passes false: the pair beats by itself from its 3 to 8 cents, the doubles paid twice for the same swell. Tried and put back: the octave string at 12 or 16 partials (the same ceiling an octave up) darkened the Twelve String preset's attack .7 st (partials 17 to 20 of the octave string sit where the main string's 34th to 40th do); the octave string a decibel louder changed nothing. The machine is noisy after a restart (the Steel Guitar reads 8 to 14 % on the same build), so the CPU is measured against a build of the committed engine, alternating six runs each. Move: Twelve-String CPU under the 12 % line by a clear margin | CPU, head -> new, six runs alternating: Twelve-String 16.4-23.2 (median 17.9) -> 9.7-17.1 (12.6); Mandolin 12.5-18.1 (14.4) -> 9.5-11.7 (10.8); Steel Guitar, unchanged code, 8.0-14.3 (11.7) -> 9.4-13.8 (10.7): a quarter to a third off the pair instruments, the rest noise. Tone: Twelve String preset attack/sustain centroid vs the steel recording -8.1/-3.2 -> -8.3/-2.7 st, Twelve-String Chime -6.6/-2.2 -> -6.6/-1.7, late halo -23.4 -> -26.2 dB (the real -31.8). Presets at full velocity: RMS within .3 dB, peaks up .1 to .25 on the pair instruments (Twelve String Bed 1.23 -> 1.37, Mandolin Offbeat Chop 1.33 -> 1.45, none over), ceiling count 45 as before. EngineTest's twelve-string check: centroid 685 -> 757 Hz, 30 dB down at C3 1.9 s, C5 .7 s. Guards: probe set identical but Pop arp +.3 dB; EngineTest 0 failed, Mac shim 0 failed | yes | d7e3971 |
| 36 | B | Worst 1 (Ambient's second cycle: the chords' stagger 59.5 ms under the 60 to 100 band; the line's identical bars 27 %) | `Synth.h` kMs: the slow stagger class 70 -> 90 ms at the knob's middle (times .5 + Strum; the class is written by the ambient chords alone, `STAG['Ambient'] = 3`), `perfmeas_113.cpp` kStag[3] 59.5 -> 76.5 to match. `perf_112.py` melody: a 'slow' phrase's own rhythm is drawn without the whole-note entry, which stays for the landing bar, so a two-bar ambient phrase is no longer a whole note on a string and the same whole note again (Freefall and Interstate read 100 % identical bars, Arcade 67). Move: Ambient chord stagger into 60 to 100 ms, the line's identical bars under 10 % | Ambient chords stagger 59.5 -> 76.5 ms at Strum .35 (60 at Strum .17, 100 at .61); Ambient lead identical bars 27 -> 0 % (every one of the ten leads 0), notes a bar 1.4 -> 1.5, sounding 88 % as before, vibrato 1.3, slides .4, harmonics .4 as before, end spread 630 -> 412 ms, empty sixteenths 91 -> 90 %. 10 library lines (the Ambient leads) change, no other style or role; the chords' library lines are the same (the class is the engine's). Guards: probe Ambient chords RMS and peak unchanged, crest +.2 dB; Ambient lead RMS +1.4 dB, peak .5; EngineTest 0 failed, Mac shim 0 failed | yes | 13259c8 |
| 37 | A | the pick's attack: the recorded steel's partial nulls sit at the same partial on every string (place .14), ours move with the bass-string widening (.1575 on A2); a pick holding one place | a pick's place no longer widens on the bass strings (fingers still do) | Steel Guitar score 16.29 to 16.17 (E2 and A2 partials closer) but Banjo 18.21 to 19.28, past the 0.3 guard: the banjo's default pick is .6 and lost its widening, and no banjo place from .13 to .24 scores under 19.0 | reverted. Also seen: the real steel's first 50 ms has 10 to 20 % non-harmonic energy (pick scrape, high) against ours 2 to 8 % (body thump, low); the owner objected to pick noise before, so left for their ear | no | - |
| 38 | B | hard rock and country bends landed on chord tones 66 and 52 % (blues and pop 100 % since cycles 28 and 33) | the chord-tone rule for every style's bends, the dice rolled before the chord test so the phrase's other dice stay, the blues' odds (.9 climax, .7) for every style | bends on chord tones 100 % in all five styles (country 16, hard rock 19); per 8 bars country bends 3.2 to 2.7, hard rock 2.2 to 2.4, blues 6.2 to 6.0, blues slides .5 to .3 and hammers 2.5 to 1.9 from the reshuffled dice; 41 library lines; probe: only p_Blues_Lead moved (rms +.6 dB, peak .4); EngineTest 0 failed, mactest 0 failed | yes | 87e576a |
| 39 | A | Studio Nylon 8 dB under the other nylons on strummed chords; 45 presets at the output ceiling | first try: finish_14 --level's trims on 84 acoustic presets. Second: trims from the chord bench (gpeaks) for the acoustic chord presets, nothing over -16 dB RMS, off the ceiling, solo and muted rows left alone, Studio Nylon up | first try rejected before any commit: nylons fell to -22.7 dB against the electrics' -18.0, the fault cycle 32 had already logged; do not use the level tool on nylons. Second: 57 trims; medians nylon -16.2 to -18.4, steel -15.9 to -18.3, twelve-string -17.4 to -18.0, parlour -13.8 to -17.5, electrics -18.0; Studio Nylon -25.3 to -19.5; ceiling 45 to 10. Cost: p_House_Lead 6 dB quieter (Deep House Guitar, set by its chord), other acoustic phrase parts 1.5 to 5 dB quieter; EngineTest 0 failed, mactest 0 failed, no probe peak over 1.45 | yes | 055a318 |
| 41 | B | Soul chords never repeat a two-bar pattern (rep2 0 %); House lead 6 dB down since cycle 39 | the hammered decoration takes its own dice instead of the ghosts'; Deep House Guitar trim 1.6 to 4.1 | Soul rep2 and rep2r 0 to 33 %, notes 16.5 to 16.8 a bar, chk 34 to 33 %; 18 library lines; p_House_Lead +2.5 dB (still 3.5 under review 7), its chord at full velocity peaks 1.49 against the 1.5 ceiling, so no further; ceiling 10; EngineTest 0 failed, mactest 0 failed | yes | 879668c |
| 42 | A | Crunch Rhythm's halo in the sustain 3 to 6 dB under the overdriven recording | not the amp: Mute .35 is a light palm mute. Mute .2 on Crunch Rhythm, Overdriven Rhythm, Warm Tube Rhythm, Power Chord Stack and Overdriven Single Coil; Drive .8 to .9 and .61 to .75 on the first and last | Crunch Rhythm halo -12.9/-14.5/-17.4 to -12.4/-13.1/-14.2 (recording -10.7/-11.5/-11.4), .4 s centroid -1.9 to -0.7 st; Overdriven Single Coil halo -14.4/-19.1 to -13.2/-16.9 (recording -12.0/-14.5) but its centroid +2.0 to +2.8 st; chord bench within .4 dB; EngineTest 0 failed, mactest 0 failed, no probe peak over 1.45 | yes | 0bd6bb7 |
| 43 | A | Metal Rhythm's sustain centroid +3.2 st over the distortion recording | the guitar's Tone .65 to .5, the amp's Tone .7 to .5 | centroid +3.0/+3.2 to +1.6/+1.5 st, halo -11.0/-11.0/-12.0 to -12.1/-12.2/-13.7 (recording -12.2/-12.0/-14.5), chord bench +.2 dB, p_Heavy_metal_Chords +.1 dB; EngineTest 0 failed, mactest 0 failed | yes | 5d9e8bc |
| 44 | A | Jazz Box Ballad's halo 10 dB under the jazz recording at .15 to .8 s | scan only: Pick, Mute, Tone, Human, reverb and amp drive, nine settings | each moved it 0 to 3 dB of the 10, the largest by making the preset much brighter; the recording also has more non-harmonic energy than the model in the first 50 ms on five of eight strings (up to 12 dB on G3), so part of the gap may be its noise. Nothing changed | no | - |
| 46 | A | Overdriven Single Coil's sustain centroid +2.8 st (from +2.0 by cycle 42), Compressed Country's +2.6 | Drive .75 to .9 and Tone .4 to .2; Compressed Country's Pickup .7 to .5 | +1.2 and +1.8 st; Overdriven Single Coil's halo gives back a dB (-13.2/-16.9 to -14.4/-17.8). Its own EngineTest run failed one check, multicore is faster (21.7 to 21.7 %), with three suites sharing four cores; cycles 47 to 49, which contain it, passed that check | yes | b706eeb |
| 47 | B | Pop chords at -11.5 dB on the probe against its lead at -25.3 | Steel Guitar trim 4.2 to 2.2 (cycle 39 had just missed it), Indie Jangle -3.5 to -2 | Steel Guitar -16.6 to -18.3 dB on the chord bench, its siblings' level; p_Pop_Chords -13.1, p_Pop_Lead -23.7; EngineTest 0 failed, mactest 0 failed | yes | 899a15d |
| 48 | A | the single coil's attack 9.6 and brightness 6.7 | DETAIL per string: the recording's centroid climbs 474 to 2599 Hz from the low to the high E, ours 909 to 1534. The pick's cutoff moves .8 octaves a string around the middle (single coil only), pickHz 5200 to 3000; 1.0 to 1.3 a string scores up to .5 better but there is one recorded guitar to go by | score 19.96 to 18.18 (brightness 6.7 to 4.2, noise 7.1 to 5.7, attack unchanged 9.6); 48 presets, no bass among them, chord bench within .5 dB; Compressed Country +0.7 st, Overdriven Single Coil +0.9, Clean Single Coil -0.1, Single Coil Clean -1.1; EngineTest 0 failed, mactest 0 failed | yes | c2b5ab6 |
| 49 | B | Country chords' identical bars 73 % | the weight on 2 and 4, one upstroke of the two-bar pattern left out, the last bar of four or more ringing from beat 3 | identical bars 13 %, two-bar repeat 80 to 50 %, notes 22.5 to 19.0, sounding 82 to 74 %; 15 library lines; EngineTest 0 failed (run alone), mactest 0 failed | yes | a10eaea |
| 51 | A | the other models' brightness per string: nylon recorded 550 to 1783 Hz from the low to the high E, ours 590 to 959; jazz and steel the same way, less | the tilt of cycle 48 as a column of the Kind table; nylon .45 octaves a string, scanned .3 to .9 and with pickHz .8 to 1.5 times | Nylon 18.26 to 16.73 (attack 9.8 to 8.9, brightness 5.9 to 4.2); Nylon Guitar centroid -2.7/+0.3 to -0.7/+1.4 st, Studio Nylon -3.3/-0.0 to -1.0/+1.2; jazz at most -.23 (tilt .3) and steel -.12 (.6), left at 0; 27 presets, chord bench within .5 dB, ceiling 10; CPU against 80c3811 within the noise; EngineTest 0 failed, mactest 0 failed, no probe peak over 1.45 | yes | 285c08f |
| 52 | A | Nylon Guitar's sustain centroid +1.4 st since cycle 51 | scan only: fd 4300 to 7100, per 28 and 38, aft .05 and .09, tau 1.3 | the score moved .07 at most (16.66 to 16.79). Nothing changed | no | - |
| 53 | B | House bass identical bars 100 %, Pop 54 %. Found on the way: `sixth` and `b7` in bassline() were 7 and 8 semitones, so the Blues boogie and Soul's last note played a flat sixth (in 1.12.0 too) | the two intervals corrected (9 and 10 in all 24 positions), minor chords' boogie to the seventh and octave, Soul's seventh only where the scale has it; House a two-bar pattern with a turn in the last bar; Pop's last bar to the octave | an audit of all 40 style and role parts (18,461 notes): Blues bass outside scale and chord 3.1 %, walk-down and passing notes (20.4 % with the major sixth over minor chords); the other parts show blue notes and passing tones; House identical bars 0 %, Pop 38 %, Blues 27 to 35 %; 59 library lines; EngineTest 0 failed, mactest 0 failed | yes | b0d39b5 |
| 54 | A | the single coil's attack 9.6 and partials 9.5, which no fit had moved | the bench's knobs scanned: Pickup 0 to 1, Tone .5 to .9, pluck place, tilt, pickHz | the recording was played near the bridge: 18.18 at Pickup .5, 15.35 at .8 (attack 7.9, partials 8.0), a better comparison and not a better model. At .8 the tilt still earns its place (18.52 without, 15.35 with .8). Presets: Single Coil Clean Pickup .8 (-0.5/+0.5 st), Clean Single Coil .6 (-0.8/+0.3), Compressed Country back to .7 (+0.5/+1.6); chord bench unchanged; EngineTest 0 failed, mactest 0 failed. Score the single coil at Pickup .8 from here on | yes | 19785bb |
| 56 | B | solo, lead and muted presets never levelled, because a chord bench misreads them | a single-note bench over every such preset | solos -15.4 to -17.9 dB, plucks median -21.0; Steel Slide -13.1 stands about 3 dB out and is left as the owner knows it. The leads that look quiet on the probe have rests or a pluck preset. Nothing changed | no | - |
| 57 | A | the humbucker has the single coil's strings but not their brightness: Crunch Rhythm 2.5 st from the recording at .4 s, sloping -1.2 st a note | tilt .8 on the humbucker; the tilt moved to Guitar.h and left out where Osc 1 plays an octave down (ModelIn::low), or fifteen bass presets would have lost their top | per note at .4 s: Crunch Rhythm 2.5 to 1.7 st, Overdriven Lead 2.5 to 2.0, Humbucker Clean 10.5 to 8.3 (its recording is a single coil), Metal Rhythm 1.8 both; the means over six notes moved .2 st at most. Single coil 15.35, nylon 16.73, jazz 16.31 as before; 35 presets within .4 dB, ceiling 10; no bass moved but Nylon Low Strings, back to its 1.12 strings; EngineTest 0 failed, mactest 0 failed | yes | 6b78cbf |
| 58 | B | the rock basses' identical bars: Punk 57 %, Hard rock 45 %, Heavy metal 38 % | every other full bar that has no fill ends with a move of its own: the octave or the fifth on the last eighth, in punk the fifth and then the octave or the scale's seventh, back on the root for the next bar | Punk 30 %, Hard rock 36 %, Heavy metal 5 %; notes a bar, sounding share, velocities and pushes as before; 17 library lines; hard rock bass outside scale and chord .4 %; probe basses within .1 dB; EngineTest 0 failed, mactest 0 failed | yes | 0ddde38 |
| 59 | A | what the other models still miss: banjo noise 9.8 and brightness 8.3, jazz 16.31; and the ceiling | tilt scanned on the banjo (-.4 to .6) and the jazz guitar (-.3 to .6); the presets that touch the ceiling listed | banjo 18.12 to 18.48, jazz 16.08 at best (-.23, the same as in cycle 51), both inside what one recording can decide. The presets at the ceiling are dead notes, chops and harmonics, quiet by RMS with one sharp peak, which the limiter is there for. Nothing changed | no | - |

## Review 3 (cycle 15, after 96e6990)

Scores against the recordings (unchanged since cycle 11; the noises of cycle 13 sit under the bench's v .7): Nylon 20.82, Steel 17.91, Single Coil 20.29, Jazz 16.31, Banjo 19.68. The parts of the score that weigh most now: Banjo noise 10.3 and brightness 9.2, Nylon partials 9.9 and attack 11.5, Single Coil partials 9.8 and attack 9.6, Steel brightness 8.7.

CPU, 16 notes held, bare model, the machine idle: Nylon 6.9 (6.8), Steel 7.7 (7.7), Twelve-String 11.4 (11.1), Single Coil 7.8 (7.7) % of a core.

Guitars presets at full velocity: 53 of 208 reach the 1.5 ceiling. Presets 1,261. Library 690 performances, 1,800 phrases.

Probe against the baseline (1.12.0), and the two new noise items (four hard E2 hits, four fast E chords, Human .35):

```
c_Campfire_Strum             held   -30.8 ( -0.0) dB  ring   -20.1 ( -0.0) dB  late   -29.5 ( -0.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -18.5 ( +3.1) dB  ring   -11.5 (+11.8) dB  late   -19.0 (+13.5) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -15.0 ( +2.5) dB  late   -21.5 ( +2.8) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -28.0 ( -0.1) dB  ring   -27.0 ( +0.2) dB  late   -42.3 ( -0.1) dB  peak     1.2 ( -0.0)
c_Steel_Guitar               held   -29.3 ( -0.0) dB  ring   -20.9 ( +0.0) dB  late   -30.4 ( -0.0) dB  peak     1.1 ( +0.0)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    15.5 ( -5.4) ms  centroid   817.3 (+42.8) Hz  halo   -37.5 ( +0.3)   -28.6 ( -0.6)   -11.8 ( -0.4) dB  late   -12.7 ( -0.0) dB  peak     0.3 ( -0.0)
n_Nylon_Guitar_6             attack    15.5 ( -0.0) ms  centroid   861.8 ( +7.8) Hz  halo   -36.8 ( +0.2)   -29.0 ( -0.0)   -12.2 ( -0.0) dB  late   -13.0 ( -0.0) dB  peak     0.6 ( +0.0)
n_Nylon_Guitar_9             attack     9.3 ( -3.1) ms  centroid   904.6 (-29.6) Hz  halo   -36.2 ( +0.9)   -29.3 ( +0.6)   -12.5 ( +0.4) dB  late   -13.3 ( -0.4) dB  peak     0.9 ( +0.0)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2403.5 (+642.3) Hz  halo   -18.0 ( +5.9)   -23.1 ( +5.6)   -17.2 ( -1.9) dB  late     0.0 ( +5.5) dB  peak     0.3 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2611.5 (+602.9) Hz  halo   -16.0 ( +6.6)   -19.6 ( +4.0)   -17.6 ( -2.3) dB  late     0.7 ( +4.1) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2710.4 (+618.3) Hz  halo   -18.5 ( +7.0)   -20.3 ( +3.4)   -20.9 ( -5.4) dB  late     0.9 ( +3.1) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( +0.0) ms  centroid  1459.4 (+232.2) Hz  halo   -29.0 ( +0.5)   -28.8 ( +0.4)   -15.9 ( +0.4) dB  late   -15.7 ( -0.1) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  1671.5 (+69.4) Hz  halo   -29.9 ( +0.7)   -29.4 ( +0.5)   -16.7 ( +0.3) dB  late   -15.7 ( -0.0) dB  peak     0.6 ( -0.0)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  1864.6 (-99.4) Hz  halo   -29.5 ( +0.8)   -29.1 ( +0.5)   -16.5 ( +0.3) dB  late   -15.7 ( +0.0) dB  peak     0.9 ( -0.0)
p_Ambient_Arp                rms   -16.3 ( +0.0) dB  peak     1.2 ( +0.0)  crest    17.7 ( -0.0) dB  bar swing     2.2 ( +0.1) dB  last-first     0.6 ( +0.0) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.3 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.8 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    19.7 ( -2.6) dB  bar swing     7.4 ( -1.3) dB  last-first    -2.5 ( +0.6) dB
p_Ambient_Lead               rms   -23.4 ( +0.5) dB  peak     0.5 ( +0.0)  crest    18.1 ( -0.5) dB  bar swing     1.9 ( +0.1) dB  last-first     0.2 ( +0.1) dB
p_Blues_Arp                  rms   -15.0 ( +0.0) dB  peak     1.2 ( +0.0)  crest    16.3 ( +0.2) dB  bar swing     0.7 ( -0.0) dB  last-first     0.1 ( +0.0) dB
p_Blues_Bass                 rms   -17.9 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.6 ( -0.1) dB  bar swing     0.7 ( +0.0) dB  last-first    -0.5 ( -0.0) dB
p_Blues_Chords               rms   -13.6 ( +0.1) dB  peak     1.5 ( +0.0)  crest    17.0 ( -0.1) dB  bar swing     0.7 ( -0.3) dB  last-first    -0.4 ( +0.4) dB
p_Blues_Lead                 rms   -20.0 ( +3.5) dB  peak     0.4 ( +0.0)  crest    12.9 ( -2.6) dB  bar swing     4.0 ( +0.6) dB  last-first    -3.7 ( -0.9) dB
p_Country_Arp                rms   -17.5 ( +0.1) dB  peak     1.0 ( +0.0)  crest    17.8 ( +0.0) dB  bar swing     4.4 ( -0.2) dB  last-first    -4.0 ( +0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.6 ( +0.1) dB  last-first    -1.2 ( -0.2) dB
p_Country_Chords             rms   -13.9 ( -0.0) dB  peak     1.4 ( +0.0)  crest    16.7 ( +0.2) dB  bar swing     1.7 ( +0.2) dB  last-first    -1.7 ( -0.6) dB
p_Country_Lead               rms   -25.6 ( +1.4) dB  peak     0.5 ( -0.0)  crest    18.8 ( -1.7) dB  bar swing     2.2 ( -3.9) dB  last-first    -2.2 ( +3.1) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.1) dB  peak     0.8 ( +0.0)  crest    17.7 ( -0.0) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.8 ( -0.1) dB
p_Hard_rock_Chords           rms   -18.6 ( -0.6) dB  peak     0.4 ( -0.1)  crest    10.2 ( -1.4) dB  bar swing     1.2 ( -2.4) dB  last-first    -0.1 ( -1.4) dB
p_Hard_rock_Lead             rms   -18.5 ( +2.4) dB  peak     0.4 ( +0.0)  crest     9.9 ( -2.1) dB  bar swing     1.8 ( -0.9) dB  last-first     1.4 ( -0.6) dB
p_Heavy_metal_Arp            rms   -16.2 ( -1.2) dB  peak     0.7 ( -0.2)  crest    13.6 ( -0.7) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -17.9 ( -2.1) dB  peak     0.6 ( -0.2)  crest    13.1 ( -0.2) dB  bar swing     0.1 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -19.8 ( +0.8) dB  peak     0.4 ( +0.0)  crest    11.0 ( -0.5) dB  bar swing     0.7 ( +0.3) dB  last-first     0.4 ( +0.3) dB
p_House_Arp                  rms   -22.9 ( +0.1) dB  peak     0.9 ( +0.0)  crest    21.5 ( +0.2) dB  bar swing     5.7 ( +0.1) dB  last-first    -1.7 ( -0.3) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.2 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.5 ( +0.1) dB
p_House_Chords               rms   -21.5 ( -1.4) dB  peak     1.3 ( -0.2)  crest    23.5 ( +0.0) dB  bar swing     1.2 ( -0.7) dB  last-first     0.7 ( -0.4) dB
p_House_Lead                 rms   -19.4 ( +0.1) dB  peak     1.1 ( +0.0)  crest    19.8 ( +0.3) dB  bar swing     5.7 ( -0.0) dB  last-first    -2.5 ( +0.1) dB
p_Jazz_Arp                   rms   -20.0 ( +1.7) dB  peak     0.4 ( -0.0)  crest    12.1 ( -1.9) dB  bar swing     1.8 ( -0.2) dB  last-first    -0.0 ( -0.2) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.0) dB  bar swing     1.8 ( +0.0) dB  last-first    -1.8 ( -0.0) dB
p_Jazz_Chords                rms   -18.6 ( +0.5) dB  peak     0.6 ( -0.3)  crest    14.3 ( -3.6) dB  bar swing     1.3 ( -0.2) dB  last-first    -1.2 ( +0.2) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -14.4 ( +0.1) dB  peak     1.0 ( +0.0)  crest    14.5 ( -0.1) dB  bar swing     4.5 ( -0.1) dB  last-first     2.7 ( +0.0) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.1 ( +0.5) dB  peak     1.4 ( +0.1)  crest    14.3 ( -0.1) dB  bar swing     2.7 ( -2.1) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.8 ( +1.3) dB  peak     0.3 ( +0.0)  crest    16.3 ( -0.8) dB  bar swing     5.9 ( -0.2) dB  last-first    -0.5 ( -0.5) dB
p_Punk_Arp                   rms   -17.0 ( +2.7) dB  peak     1.0 ( +0.2)  crest    17.0 ( -1.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -1.7 ( +0.0) dB
p_Punk_Bass                  rms   -17.5 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.9 ( -0.3) dB  bar swing     1.6 ( -0.3) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.9 ( -0.0) dB  peak     0.5 ( -0.1)  crest    13.1 ( -1.2) dB  bar swing     2.0 ( +0.1) dB  last-first    -2.0 ( -0.1) dB
p_Punk_Lead                  rms   -16.8 ( -0.0) dB  peak     0.4 ( +0.0)  crest     7.8 ( +0.3) dB  bar swing     1.9 ( -0.2) dB  last-first    -0.2 ( -0.0) dB
p_Soul_Arp                   rms   -17.3 ( +0.1) dB  peak     1.0 ( -0.0)  crest    17.2 ( -0.1) dB  bar swing     3.2 ( +0.0) dB  last-first    -2.5 ( -0.0) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.1) dB  bar swing     2.7 ( +0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -17.9 ( -0.6) dB  peak     0.7 ( -0.4)  crest    14.4 ( -3.0) dB  bar swing     2.4 ( -1.2) dB  last-first    -0.2 ( -1.7) dB
p_Soul_Lead                  rms   -24.8 ( +0.6) dB  peak     0.6 ( -0.0)  crest    21.0 ( -1.2) dB  bar swing     2.0 ( -0.4) dB  last-first     0.8 ( -0.4) dB
x_Noises_Single_Coil         rms   -11.0 dB  peak     1.5  crest    14.4 dB  bar swing     7.4 dB  last-first     4.8 dB
x_Noises_Steel_Guitar        rms   -13.9 dB  peak     1.4  crest    16.9 dB  bar swing     6.1 dB  last-first     3.1 dB
```

Performances after cycle 14 (three new columns since cycle 12: rep2 = a bar equal to the bar two back, open = open strings among the sounded notes, rise = the last bar's velocity over the first's):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 open rise
Ambient / Arp             10    4.0   100%  0.00 0.00    0%    0%    0.0     9%    75%   83%   0.0  0.0  0.0  0.0  0.0  575.3   1.9   1.6  0.0 0.61   40%   57%    0%   +1%
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%    0%   -7%
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%    0%   -6%
Ambient / Lead            10    1.8    54%  0.00 0.00    0%    0%    0.0    15%    89%    3%   1.2  0.0  0.2  1.4  0.0  178.1   4.0   4.2  4.3 0.29   16%   15%    0%  +22%
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.7   1.0   4.6  0.9 0.54   35%   19%   50%   +4%
Blues / Bass              20    8.4    84%  0.00 0.00    0%  100%    0.0    10%    48%   45%   0.0  0.0  0.0  0.0  0.0   41.5   0.0   2.1  0.0 0.56   61%   23%    1%   -1%
Blues / Chords            20   21.2    75%  3.24 0.00   10%   28%   35.7    18%    57%    0%   0.0  0.0  0.0  0.0  0.0    0.0   2.0   2.1  0.0 0.62   31%   48%   43%   -0%
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    1%   3.7  3.9  0.5  2.4  0.0   57.8   2.0   6.2  1.8 0.28   25%    1%    2%  +28%
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   59%   -2%
Country / Bass            15    4.3    92%  0.00 0.00    0%    0%    0.0     9%    73%   23%   0.0  0.0  0.0  2.7  0.0   17.6   0.0   2.7  0.0 0.56   74%   20%    0%   +0%
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%   80%   36%   -1%
Country / Lead            15    3.6    58%  0.00 0.00    0%   32%    0.0    23%    77%    0%   2.1  3.6  0.3  2.9  0.0   91.9   0.0   4.5  1.6 0.18   18%    5%    0%  +44%
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   34%  +11%
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%    4%   -1%
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    5.9    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%    2%   -2%
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   19%    0.0    15%    54%    0%   0.2  1.8  0.8  9.0  0.0   24.4  -2.0   5.4  0.8 0.73   24%    0%   29%  +13%
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%    1%   +1%
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%    0%   +0%
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    5.9    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%    1%   +0%
Heavy metal / Lead        22    7.4    82%  0.00 0.00    0%   55%    0.0    12%    54%    5%   0.0  0.0  0.0  6.2  0.0   26.0  -3.0   7.5  0.5 0.36   24%    0%   79%   +6%
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%   50%   +2%
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   26.3   0.0   3.2  0.0 0.59    4%  100%    1%   +1%
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    5.9     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   56%   +2%
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%    0%  +25%
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45   38%   42%    0%   -0%
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%    4%   -1%
Jazz / Chords             20   12.6    45%  3.00 0.00    0%    0%   35.7     8%    74%   18%   0.0  0.0  0.0  0.0  0.0    0.0   0.6   3.2  0.8 0.40   26%   60%   25%   -2%
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%    0%  +26%
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   47%   +2%
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   20.7   0.0   2.8  0.0 0.49   64%   62%    0%   +0%
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   64%   +6%
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28   25%   14%    0%  +29%
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%    5%   +2%
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%    0%   +0%
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    5.9     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%    5%   +1%
Punk / Lead               17    7.3    80%  0.00 0.00    0%   22%    0.0    14%    54%    0%   0.1  0.0  0.0  9.1  0.0   30.4  -5.0   5.9  0.8 0.57   15%    0%   28%   +8%
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%    3%   -1%
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.0   2.7   3.3  0.0 0.78   26%   17%    1%   -5%
Soul / Chords             18   17.2    86%  2.44 0.00   31%    0%    5.9    16%    38%    0%   0.0  0.0  0.0  6.0  0.0    0.0   3.0   3.3  0.0 0.61   46%   50%   14%   -0%
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16   17%   10%    0%  +23%

ALL / Arp                170    7.6    89%  0.82 0.08    0%   48%    5.7    12%    56%   33%   0.0  0.0  0.0  0.0  0.0  221.5  -0.0   3.9  0.4 0.49   46%   35%   24%   +2%
ALL / Bass               175    7.0    87%  0.00 0.00    0%   58%    0.0    10%    57%   34%   0.0  0.0  0.1  0.2  0.1   40.8  -0.7   2.9  0.0 0.49   33%   42%    1%   -1%
ALL / Chords             175   17.5    73%  2.91 0.00   14%   30%   20.6    13%    55%   26%   0.0  0.0  0.0  0.6  0.0    0.0  -0.3   3.4  0.2 0.51   49%   58%   24%   -0%
ALL / Lead               170    4.5    65%  0.00 0.00    0%   14%    0.0    14%    72%    1%   1.7  1.0  0.3  4.4  0.0   66.2  -0.1   5.6  1.5 0.35   19%    7%   17%  +22%
```

Against the targets: Heavy metal chords palm 61 %, strings 2.93, identical bars 71 %, pushes -3 (all in band); Hard rock chords sounding 62 %; Punk chords stagger 5.9, strings 3.0, velocity spread 8 %; Country bass alternation 74 %, lead ghosts 32 %; Soul chords chk 31 %, on the top strings; House chords chk 52 %, open full chords 0 a bar; Pop chords open 64 %, two-bar repeat, rise +6 % (+12 on the four-bar phrases); picked-note end spreads above 15 ms everywhere but Country bass (17.6, no palm) and Jazz bass 19.2; lead sounding 51 to 61 % (riff leads 80 to 82); vibrato 1.2 to 3.7 per 8 bars at 4.2 to 7.5 phrases; velocity to brightness 1.8 to 4.1 st; attacks in band.

### Worst ten, rebuilt

1. (A) The bench scores have moved 0.1 in fourteen cycles (Steel 18.02 -> 17.91, the others within .15): no cycle has aimed at the score itself. Banjo's noise part 10.3, Single Coil's 7.2, Nylon's attack 11.5 and partials 9.9.
2. (B) Blues has had no cycle: the swing (target 1.6 to 2.2) and the turnaround in the last two bars are unmeasured; Blues lead bends 3.9 per 8 bars at 6.2 phrases (in band per phrase).
3. (B) Jazz has had no cycle: chord pushes average 0.6 ms (target 2 to 10 ms early), the lead's landings on chord tones are unmeasured; Jazz lead sounding 51 % (in band).
4. (A) Track A6, acoustic detail: the twelve-string's pairs, the parlour's size, Tone as string age; the acoustics read 5 to 9 st darker than the FluidR3 acoustics on the preset bench (review 2).
5. (B) Ambient lead sounds 54 % of the time (target 85 or more), the Ambient arp plays 4.0 notes a bar (target under 3).
6. (B) Hard rock and Punk leads carry 9 hammer-ons per 8 bars; a punk riff has few.
7. (A) 53 of 208 Guitars presets reach the 1.5 ceiling at full velocity.
8. (B) Soul chords carry 6.0 hammers per 8 bars (target 2 to 4); House chords' stagger 5.9 ms (target 7 to 15).
9. (A) Track A8 (drop D and DADGAD) and A7 (double tracking, only if under half a voice's CPU) are unbuilt.
10. (B) Country double stops unmeasured; second cycles owed to Soul, House, Hard rock, Country, Pop and Punk; Blues, Jazz and Ambient owed two each.

Track A: A1 amps, A2 cabinet mic, A3 named sounds, A4 velocity, A5 player noises built; A6 next. Style cycles so far: Soul 1, House 1, Hard rock 1, Heavy metal 2, Country 1 (+ the strum class for Country, Pop, Jazz, Blues chords), Pop 1, Punk 1; Blues, Jazz, Ambient 0. Reviews quiet: none yet (every review has moved the worst ten).

Plan: cycle 16 (A) worst 1 (a score cycle on the banjo and the single coil), 17 (B) worst 2 (Blues), 18 (A) worst 4 (A6), 19 (B) worst 3 (Jazz), 20 review 4. Then A8 tunings, Ambient, the ceiling, the leads' hammer-ons, Soul and House, and the second cycles of every style.

Checkpoint 3: `tapparsaw-1.13/checkpoints/Checkpoint 3 (cycle 15) - pop chords, metal and punk riffs, pick velocity, player noises.mp3` (+ timings, 2:29): Pop chords, Heavy metal arp, Punk arp, Punk bass and the Steel Guitar's v .9 and v .3 notes before (1.12.0) and after, then the two noise items. Ledger copy `checkpoints/ledger-cycle15.md`.

## Review 4 (cycle 20, after a89d3a4)

Scores against the recordings: Nylon 20.82, Steel 17.91, Single Coil 19.96 (20.29 at review 3), Jazz 16.31, Banjo 18.21 (19.68). Biggest parts left: Nylon attack 11.5 and partials 9.9, Single Coil partials 9.7 and attack 9.6, Banjo noise 9.8, Steel brightness 8.7.

CPU, 16 notes held, bare model, the machine idle:

```
Nylon Guitar     6.9 % of a core with 16 notes
Steel Guitar     7.7 % of a core with 16 notes
Twelve-String   11.1 % of a core with 16 notes
Single Coil Guitar   7.7 % of a core with 16 notes
Banjo            6.4 % of a core with 16 notes
```

Guitars presets at full velocity: 53 of 208 reach the 1.5 ceiling. Presets 1,261. Library 690 performances, 1,800 phrases. Lead landings on chord tones (the writer's count): Jazz 100 %, Country 96, Blues 93, the rest 100.

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -30.8 ( -0.0) dB  ring   -20.1 ( -0.0) dB  late   -29.5 ( -0.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -18.5 ( +3.1) dB  ring   -11.6 (+11.7) dB  late   -19.1 (+13.4) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -28.0 ( -0.1) dB  ring   -27.0 ( +0.2) dB  late   -42.3 ( -0.1) dB  peak     1.2 ( -0.0)
c_Steel_Guitar               held   -29.3 ( -0.0) dB  ring   -20.9 ( +0.0) dB  late   -30.4 ( -0.0) dB  peak     1.1 ( +0.0)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    15.5 ( -5.4) ms  centroid   817.3 (+42.8) Hz  halo   -37.5 ( +0.3)   -28.6 ( -0.6)   -11.8 ( -0.4) dB  late   -12.7 ( -0.0) dB  peak     0.3 ( -0.0)
n_Nylon_Guitar_6             attack    15.5 ( -0.0) ms  centroid   861.8 ( +7.8) Hz  halo   -36.8 ( +0.2)   -29.0 ( -0.0)   -12.2 ( -0.0) dB  late   -13.0 ( -0.0) dB  peak     0.6 ( +0.0)
n_Nylon_Guitar_9             attack     9.3 ( -3.1) ms  centroid   904.6 (-29.6) Hz  halo   -36.2 ( +0.9)   -29.3 ( +0.6)   -12.5 ( +0.4) dB  late   -13.3 ( -0.4) dB  peak     0.9 ( +0.0)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2403.5 (+642.3) Hz  halo   -18.0 ( +5.9)   -23.1 ( +5.6)   -17.2 ( -1.9) dB  late     0.0 ( +5.5) dB  peak     0.3 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2611.5 (+602.9) Hz  halo   -16.0 ( +6.6)   -19.6 ( +4.0)   -17.6 ( -2.3) dB  late     0.7 ( +4.1) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2710.4 (+618.3) Hz  halo   -18.5 ( +7.0)   -20.3 ( +3.4)   -20.9 ( -5.4) dB  late     0.9 ( +3.1) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( +0.0) ms  centroid  1459.4 (+232.2) Hz  halo   -29.0 ( +0.5)   -28.8 ( +0.4)   -15.9 ( +0.4) dB  late   -15.7 ( -0.1) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  1671.5 (+69.4) Hz  halo   -29.9 ( +0.7)   -29.4 ( +0.5)   -16.7 ( +0.3) dB  late   -15.7 ( -0.0) dB  peak     0.6 ( -0.0)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  1864.6 (-99.4) Hz  halo   -29.5 ( +0.8)   -29.1 ( +0.5)   -16.5 ( +0.3) dB  late   -15.7 ( +0.0) dB  peak     0.9 ( -0.0)
p_Ambient_Arp                rms   -16.3 ( +0.0) dB  peak     1.2 ( +0.0)  crest    17.7 ( -0.0) dB  bar swing     2.2 ( +0.1) dB  last-first     0.6 ( +0.0) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    19.7 ( -2.6) dB  bar swing     7.4 ( -1.3) dB  last-first    -2.5 ( +0.6) dB
p_Ambient_Lead               rms   -23.2 ( +0.7) dB  peak     0.6 ( +0.0)  crest    18.2 ( -0.4) dB  bar swing     1.9 ( +0.1) dB  last-first     0.4 ( +0.2) dB
p_Blues_Arp                  rms   -15.0 ( +0.1) dB  peak     1.2 ( +0.0)  crest    16.3 ( +0.2) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( +0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -13.5 ( +0.2) dB  peak     1.5 ( +0.0)  crest    16.9 ( -0.1) dB  bar swing     0.6 ( -0.5) dB  last-first    -0.5 ( +0.3) dB
p_Blues_Lead                 rms   -19.8 ( +3.7) dB  peak     0.4 ( +0.0)  crest    12.8 ( -2.7) dB  bar swing     3.9 ( +0.6) dB  last-first    -3.5 ( -0.7) dB
p_Country_Arp                rms   -17.5 ( +0.1) dB  peak     1.0 ( +0.0)  crest    17.8 ( +0.0) dB  bar swing     4.4 ( -0.2) dB  last-first    -4.0 ( +0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.6 ( +0.1) dB  last-first    -1.2 ( -0.2) dB
p_Country_Chords             rms   -13.9 ( -0.0) dB  peak     1.4 ( +0.0)  crest    16.7 ( +0.2) dB  bar swing     1.7 ( +0.2) dB  last-first    -1.7 ( -0.6) dB
p_Country_Lead               rms   -25.2 ( +1.8) dB  peak     0.5 ( -0.0)  crest    18.5 ( -2.0) dB  bar swing     1.9 ( -4.1) dB  last-first    -1.9 ( +3.3) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -18.6 ( -0.5) dB  peak     0.4 ( -0.1)  crest    10.2 ( -1.4) dB  bar swing     1.2 ( -2.4) dB  last-first    -0.1 ( -1.4) dB
p_Hard_rock_Lead             rms   -18.7 ( +2.1) dB  peak     0.4 ( +0.0)  crest    10.3 ( -1.7) dB  bar swing     1.8 ( -0.9) dB  last-first     1.3 ( -0.7) dB
p_Heavy_metal_Arp            rms   -16.2 ( -1.2) dB  peak     0.7 ( -0.2)  crest    13.6 ( -0.7) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -17.9 ( -2.1) dB  peak     0.6 ( -0.2)  crest    13.0 ( -0.2) dB  bar swing     0.1 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -19.8 ( +0.8) dB  peak     0.4 ( +0.0)  crest    11.0 ( -0.5) dB  bar swing     0.7 ( +0.3) dB  last-first     0.4 ( +0.3) dB
p_House_Arp                  rms   -22.9 ( +0.1) dB  peak     0.9 ( +0.0)  crest    21.5 ( +0.2) dB  bar swing     5.7 ( +0.1) dB  last-first    -1.7 ( -0.3) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.3 ( -0.2)  crest    23.6 ( +0.1) dB  bar swing     1.1 ( -0.8) dB  last-first     0.7 ( -0.5) dB
p_House_Lead                 rms   -19.4 ( +0.1) dB  peak     1.1 ( +0.0)  crest    19.8 ( +0.3) dB  bar swing     5.7 ( -0.0) dB  last-first    -2.5 ( +0.1) dB
p_Jazz_Arp                   rms   -20.0 ( +1.6) dB  peak     0.4 ( -0.0)  crest    12.1 ( -1.9) dB  bar swing     1.8 ( -0.3) dB  last-first    -0.0 ( -0.2) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -16.1 ( -1.5) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     3.8 ( -0.8) dB  last-first     3.2 ( +0.5) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.1 ( +0.5) dB  peak     1.4 ( +0.1)  crest    14.3 ( -0.1) dB  bar swing     2.7 ( -2.1) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.3 ( +1.9) dB  peak     0.3 ( +0.0)  crest    16.0 ( -1.2) dB  bar swing     6.0 ( -0.0) dB  last-first    -0.5 ( -0.5) dB
p_Punk_Arp                   rms   -16.9 ( +2.8) dB  peak     1.0 ( +0.2)  crest    17.2 ( -1.0) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.5 ( +0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.9 ( -0.0) dB  peak     0.5 ( -0.1)  crest    13.1 ( -1.2) dB  bar swing     2.0 ( +0.0) dB  last-first    -2.0 ( -0.0) dB
p_Punk_Lead                  rms   -16.8 ( +0.0) dB  peak     0.3 ( +0.0)  crest     7.6 ( +0.0) dB  bar swing     1.8 ( -0.3) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Arp                   rms   -17.3 ( +0.1) dB  peak     1.0 ( -0.0)  crest    17.2 ( -0.1) dB  bar swing     3.2 ( +0.0) dB  last-first    -2.5 ( -0.0) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -18.0 ( -0.7) dB  peak     0.7 ( -0.4)  crest    14.5 ( -3.0) dB  bar swing     2.5 ( -1.2) dB  last-first    -0.1 ( -1.7) dB
p_Soul_Lead                  rms   -24.5 ( +0.9) dB  peak     0.7 ( -0.0)  crest    20.9 ( -1.3) dB  bar swing     2.2 ( -0.1) dB  last-first     1.0 ( -0.1) dB
```

Performances after cycle 19 (swng = the long eighth over the short one, turn = a chromatic walk-down in the second-last bar):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 open rise swng turn
Ambient / Arp             10    4.0   100%  0.00 0.00    0%    0%    0.0     9%    75%   83%   0.0  0.0  0.0  0.0  0.0  575.3   1.9   1.6  0.0 0.61   40%   57%    0%   +1% 1.00    0%
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%    0%   -7% 1.00    0%
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%    0%   -6% 1.00    0%
Ambient / Lead            10    1.8    54%  0.00 0.00    0%    0%    0.0    15%    89%    3%   1.2  0.0  0.2  1.4  0.0  178.1   4.0   4.2  4.3 0.29   16%   15%    0%  +22% 1.00    0%
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.6   1.0   4.6  0.9 0.54   35%   19%   50%   +4% 1.86    0%
Blues / Bass              20    7.7    83%  0.00 0.00    0%   98%    0.0    10%    53%   27%   0.0  0.0  0.0  0.0  0.0   39.8   0.0   2.1  0.0 0.29   56%    5%    1%   -0% 1.86   93%
Blues / Chords            20   20.2    77%  3.20 0.00   10%   24%   35.7    18%    56%    0%   0.0  0.0  0.0  0.0  0.0   41.2   1.9   2.1  0.0 0.69   29%   24%   41%   -0% 1.86   93%
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    1%   3.7  3.9  0.5  2.4  0.0   56.9   2.0   6.2  1.8 0.28   25%    1%    2%  +28% 1.86    0%
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   59%   -2% 1.00    0%
Country / Bass            15    4.3    92%  0.00 0.00    0%    0%    0.0     9%    73%   23%   0.0  0.0  0.0  2.7  0.0   17.6   0.0   2.7  0.0 0.56   74%   20%    0%   +0% 1.00    0%
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%   80%   36%   -1% 1.00    0%
Country / Lead            15    3.6    58%  0.00 0.00    0%   32%    0.0    23%    77%    0%   2.1  3.6  0.3  2.9  0.0   91.9   0.0   4.5  1.6 0.18   18%    5%    0%  +44% 1.00    0%
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   34%  +11% 1.00    0%
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%    4%   -1% 1.00    0%
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    5.9    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%    2%   -2% 1.00    0%
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   19%    0.0    15%    54%    0%   0.2  1.8  0.8  9.0  0.0   24.4  -2.0   5.4  0.8 0.73   24%    0%   29%  +13% 1.00    0%
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%    1%   +1% 1.00    0%
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%    0%   +0% 1.00    0%
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    5.9    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%    1%   +0% 1.00    0%
Heavy metal / Lead        22    7.4    82%  0.00 0.00    0%   55%    0.0    12%    54%    5%   0.0  0.0  0.0  6.2  0.0   26.0  -3.0   7.5  0.5 0.36   24%    0%   79%   +6% 1.00    0%
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%   50%   +2% 1.11    0%
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   26.3   0.0   3.2  0.0 0.59    4%  100%    1%   +1% 1.11    0%
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    5.9     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   56%   +2% 1.11    0%
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%    0%  +25% 1.11    0%
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45   38%   42%    0%   -0% 2.26    0%
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%    4%   -1% 2.26    0%
Jazz / Chords             20    9.0    46%  3.00 0.00    0%    0%   35.7     8%    81%   10%   0.0  0.0  0.0  0.0  0.0    0.0  -3.1   7.2  1.6 0.41   27%   62%   25%   -1% 2.26    0%
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%    0%  +26% 2.26    0%
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   47%   +2% 1.00    0%
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   20.7   0.0   2.8  0.0 0.49   64%   62%    0%   +0% 1.00    0%
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   64%   +6% 1.00    0%
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28   25%   14%    0%  +29% 1.00    0%
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%    5%   +2% 1.00    0%
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%    0%   +0% 1.00    0%
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    5.9     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%    5%   +1% 1.00    0%
Punk / Lead               17    7.3    80%  0.00 0.00    0%   22%    0.0    14%    54%    0%   0.1  0.0  0.0  9.1  0.0   30.4  -5.0   5.9  0.8 0.57   15%    0%   28%   +8% 1.00    0%
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%    3%   -1% 1.42    0%
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.0   2.7   3.3  0.0 0.78   26%   17%    1%   -5% 1.42    0%
Soul / Chords             18   17.2    86%  2.44 0.00   31%    0%    5.9    16%    38%    0%   0.0  0.0  0.0  6.0  0.0    0.0   3.0   3.3  0.0 0.61   46%   50%   14%   -0% 1.42    0%
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16   17%   10%    0%  +23% 1.42    0%

ALL / Arp                170    7.6    89%  0.82 0.08    0%   48%    5.7    12%    56%   33%   0.0  0.0  0.0  0.0  0.0  221.5  -0.0   3.9  0.4 0.49   46%   35%   24%   +2% 1.30    0%
ALL / Bass               175    6.9    87%  0.00 0.00    0%   58%    0.0    10%    57%   32%   0.0  0.0  0.1  0.2  0.1   40.6  -0.7   2.9  0.0 0.46   32%   39%    1%   -1% 1.30   13%
ALL / Chords             175   16.9    73%  2.91 0.00   14%   29%   20.6    13%    55%   24%   0.0  0.0  0.0  0.6  0.0    4.7  -0.7   3.8  0.3 0.52   49%   55%   24%   -0% 1.30   13%
ALL / Lead               170    4.5    65%  0.00 0.00    0%   14%    0.0    14%    72%    1%   1.7  1.0  0.3  4.4  0.0   66.1  -0.1   5.6  1.5 0.35   19%    7%   17%  +22% 1.30    0%
```

Against the targets, new since review 3: Blues swing 1.86 (1.6 to 2.2) and a turnaround in 93 % of its four-bar-and-longer chord and bass phrases; Jazz chord pushes -3.1 ms (2 to 10 early), strings per hit 3.0, landings 100 %; Pop chords open 64 %; metal and punk end spreads 23 to 26 ms. Still outside: Ambient lead sounding 54 % (85 or more) and arp 4.0 notes a bar (under 3); Soul chord hammers 6.0 per 8 bars (2 to 4); House chord stagger 5.9 ms (7 to 15); Hard rock and Punk leads 9 hammer-ons per 8 bars.

### Worst ten, rebuilt

1. (A) Track A8 (drop D and DADGAD) is unbuilt; the performances and the chord voicer know only standard tuning.
2. (B) Ambient lead sounds 54 % of the time (target 85 or more); the Ambient arp plays 4.0 notes a bar (target under 3).
3. (A) The nylon's attack part 11.5 and partials 9.9, the steel's brightness 8.7: neither has had a fit since 1.12 (the fit tool took 1.5 off the banjo in cycle 16).
4. (B) Hard rock and Punk leads carry 9 hammer-ons per 8 bars; Soul chords 6.0 hammers (target 2 to 4); House chords' stagger 5.9 ms (target 7 to 15).
5. (A) 53 of 208 Guitars presets reach the 1.5 ceiling at full velocity.
6. (B) Country double stops unmeasured; Country's second cycle owed.
7. (A) Track A7, double tracking: the CPU of a second voice unmeasured, the decision not taken.
8. (B) Second cycles owed to Soul, House, Hard rock, Pop and Punk; Blues, Jazz and Ambient owe one more each after this round.
9. (A) The acoustic presets read 5 to 9 st darker than the FluidR3 acoustics on the preset bench (review 2): the presets' cutoffs, not the model.
10. (B) The Jazz swing ratio 2.26 (sub 58) is unjudged against a target; at 80 to 126 BPM a comper's ratio runs 1.5 to 2.5.

Track A: A1 to A6 built; A7 and A8 open. Style cycles so far: Soul 1, House 1, Hard rock 1, Heavy metal 2, Country 1 (+ the strum class), Pop 1, Punk 1, Blues 1, Jazz 1; Ambient 0. Reviews quiet: none yet.

Plan: cycle 21 (A) worst 1 (A8 tunings), 22 (B) worst 2 (Ambient), 23 (A) worst 3 (a fit for the nylon and the steel), 24 (B) worst 4 (hammer-ons, Soul hammers, House stagger), 25 review 5. Then the ceiling, Country, A7, the second cycles.

Checkpoint 4: `tapparsaw-1.13/checkpoints/Checkpoint 4 (cycle 20) - blues, jazz, banjo and single coil refits, twelve-string, string age.mp3` (+ timings, 2:54): Blues chords and bass, Jazz chords (before 1.12.0, after now), then bare-model notes rendered by the 1.12.0 and the current model bench: Banjo A3 and A4, Single Coil E3, Twelve-String E3, Parlour and Steel E3, Humbucker at Tone .1 and .95 (old and new strings). Ledger copy `checkpoints/ledger-cycle20.md`.

## Review 5 (cycle 25, after 72ac8ed)

Scores against the recordings: Nylon 18.26 (20.82 at review 4), Steel 16.29 (17.91), Single Coil 19.96, Jazz 16.31, Banjo 18.21. Biggest parts left: Single Coil partials 9.7 and attack 9.6, Nylon attack 9.8 and partials 9.0, Banjo noise 9.8, Jazz partials 8.7.

CPU, 16 notes held, bare model, the machine idle (the Mandolin reads 10.8 to 14.1 on repeated runs of the 1.12.0 and the current bench alike: machine noise, no change):

```
Nylon Guitar     7.5 % of a core with 16 notes
Steel Guitar     7.9 % of a core with 16 notes
Twelve-String   11.7 % of a core with 16 notes
Single Coil Guitar   9.0 % of a core with 16 notes
Banjo            6.4 % of a core with 16 notes
Mandolin        13.4 % of a core with 16 notes
```

Guitars presets at full velocity: 49 of 210 reach the 1.5 ceiling (53 of 208 at review 4). Presets 1,263. Library 690 performances, 1,800 phrases. Parameters: Tuning appended (Standard, Drop D, DADGAD).

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -24.6 ( +6.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -18.5 ( +3.1) dB  ring   -11.6 (+11.7) dB  late   -19.1 (+13.4) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -28.7 ( -0.8) dB  ring   -23.0 ( +4.3) dB  late   -33.2 ( +9.0) dB  peak     1.2 ( -0.0)
c_Steel_Guitar               held   -23.4 ( +5.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.2 ( +0.1)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    15.4 ( -5.4) ms  centroid   906.6 (+132.0) Hz  halo   -38.4 ( -0.6)   -31.4 ( -3.4)   -15.3 ( -3.9) dB  late   -16.2 ( -3.6) dB  peak     0.3 ( -0.0)
n_Nylon_Guitar_6             attack    15.6 ( +0.1) ms  centroid  1014.2 (+160.2) Hz  halo   -36.3 ( +0.7)   -31.2 ( -2.3)   -15.4 ( -3.2) dB  late   -16.0 ( -3.1) dB  peak     0.6 ( -0.0)
n_Nylon_Guitar_9             attack    17.6 ( +5.2) ms  centroid  1112.4 (+178.2) Hz  halo   -34.9 ( +2.2)   -31.2 ( -1.3)   -15.6 ( -2.7) dB  late   -15.9 ( -3.0) dB  peak     0.9 ( +0.0)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2403.5 (+642.3) Hz  halo   -18.0 ( +5.9)   -23.1 ( +5.6)   -17.2 ( -1.9) dB  late     0.0 ( +5.5) dB  peak     0.3 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2611.5 (+602.9) Hz  halo   -16.0 ( +6.6)   -19.6 ( +4.0)   -17.6 ( -2.3) dB  late     0.7 ( +4.1) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2710.4 (+618.3) Hz  halo   -18.5 ( +7.0)   -20.3 ( +3.4)   -20.9 ( -5.4) dB  late     0.9 ( +3.1) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1889.3 (+662.1) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.3 ( -0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2162.0 (+559.8) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.5 ( -0.1)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2432.9 (+468.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.8 ( -0.1)
p_Ambient_Arp                rms   -18.5 ( -2.2) dB  peak     1.1 ( -0.1)  crest    19.4 ( +1.7) dB  bar swing    11.9 ( +9.8) dB  last-first   -11.7 (-12.2) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    19.7 ( -2.6) dB  bar swing     7.4 ( -1.3) dB  last-first    -2.5 ( +0.6) dB
p_Ambient_Lead               rms   -25.2 ( -1.3) dB  peak     0.5 ( -0.1)  crest    18.8 ( +0.2) dB  bar swing     1.6 ( -0.2) dB  last-first     0.9 ( +0.7) dB
p_Blues_Arp                  rms   -15.0 ( +0.1) dB  peak     1.2 ( +0.0)  crest    16.3 ( +0.2) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( +0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -13.5 ( +0.2) dB  peak     1.5 ( +0.0)  crest    16.9 ( -0.1) dB  bar swing     0.6 ( -0.5) dB  last-first    -0.5 ( +0.3) dB
p_Blues_Lead                 rms   -19.8 ( +3.7) dB  peak     0.4 ( +0.0)  crest    12.8 ( -2.7) dB  bar swing     3.9 ( +0.6) dB  last-first    -3.5 ( -0.7) dB
p_Country_Arp                rms   -17.5 ( +0.1) dB  peak     1.0 ( +0.0)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.6 ( +0.1) dB  last-first    -1.2 ( -0.2) dB
p_Country_Chords             rms   -13.2 ( +0.7) dB  peak     1.4 ( +0.1)  crest    16.2 ( -0.4) dB  bar swing     2.8 ( +1.3) dB  last-first    -2.7 ( -1.7) dB
p_Country_Lead               rms   -25.2 ( +1.8) dB  peak     0.5 ( -0.0)  crest    18.5 ( -2.0) dB  bar swing     1.9 ( -4.1) dB  last-first    -1.9 ( +3.3) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -18.4 ( -0.3) dB  peak     0.4 ( -0.1)  crest    10.1 ( -1.5) dB  bar swing     1.0 ( -2.6) dB  last-first    -0.3 ( -1.5) dB
p_Hard_rock_Lead             rms   -19.4 ( +1.5) dB  peak     0.4 ( +0.0)  crest    10.9 ( -1.1) dB  bar swing     1.4 ( -1.3) dB  last-first     0.6 ( -1.4) dB
p_Heavy_metal_Arp            rms   -16.2 ( -1.2) dB  peak     0.7 ( -0.2)  crest    13.6 ( -0.7) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -17.8 ( -1.9) dB  peak     0.6 ( -0.2)  crest    12.7 ( -0.6) dB  bar swing     0.3 ( +0.1) dB  last-first     0.0 ( -0.1) dB
p_Heavy_metal_Lead           rms   -19.4 ( +1.2) dB  peak     0.4 ( +0.0)  crest    10.6 ( -0.9) dB  bar swing     0.5 ( +0.1) dB  last-first     0.3 ( +0.2) dB
p_House_Arp                  rms   -22.7 ( +0.2) dB  peak     0.8 ( -0.0)  crest    21.0 ( -0.3) dB  bar swing     5.6 ( +0.0) dB  last-first    -1.7 ( -0.2) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -19.2 ( +0.2) dB  peak     0.9 ( -0.1)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -20.0 ( +1.6) dB  peak     0.4 ( -0.0)  crest    12.1 ( -1.9) dB  bar swing     1.8 ( -0.3) dB  last-first    -0.0 ( -0.2) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -16.1 ( -1.5) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     3.8 ( -0.8) dB  last-first     3.2 ( +0.5) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.5 ( +0.0) dB  peak     1.4 ( +0.0)  crest    14.4 ( +0.1) dB  bar swing     2.9 ( -2.0) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.3 ( +1.9) dB  peak     0.3 ( +0.0)  crest    16.0 ( -1.2) dB  bar swing     6.0 ( -0.0) dB  last-first    -0.5 ( -0.5) dB
p_Punk_Arp                   rms   -16.9 ( +2.8) dB  peak     1.0 ( +0.2)  crest    17.2 ( -1.0) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.5 ( +0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -19.0 ( -0.1) dB  peak     0.5 ( -0.0)  crest    13.7 ( -0.6) dB  bar swing     1.7 ( -0.3) dB  last-first    -1.7 ( +0.3) dB
p_Punk_Lead                  rms   -16.8 ( +0.0) dB  peak     0.3 ( +0.0)  crest     7.6 ( +0.1) dB  bar swing     1.8 ( -0.2) dB  last-first    -0.2 ( -0.0) dB
p_Soul_Arp                   rms   -16.9 ( +0.4) dB  peak     1.0 ( -0.0)  crest    16.9 ( -0.5) dB  bar swing     3.0 ( -0.1) dB  last-first    -2.3 ( +0.2) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -17.9 ( -0.7) dB  peak     0.6 ( -0.4)  crest    13.9 ( -3.5) dB  bar swing     2.8 ( -0.9) dB  last-first     0.8 ( -0.8) dB
p_Soul_Lead                  rms   -24.5 ( +0.9) dB  peak     0.7 ( -0.0)  crest    20.9 ( -1.3) dB  bar swing     2.2 ( -0.1) dB  last-first     1.0 ( -0.1) dB
```

Performances after cycle 24:

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 open rise swng turn
Ambient / Arp             10    2.7   100%  0.00 0.00    0%    0%    0.0    12%    83%   17%   0.0  0.0  0.0  0.0  1.4  604.7   1.5   1.6  0.0 0.32   40%   50%    0%  -16% 1.00    0%
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%    0%   -7% 1.00    0%
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%    0%   -6% 1.00    0%
Ambient / Lead            10    1.4    88%  0.00 0.00    0%    0%    0.0    14%    91%   27%   1.3  0.0  0.2  0.7  0.4  629.5   4.0   4.0  1.0 0.60   22%   47%    0%  +22% 1.00    0%
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.6   1.0   4.6  0.9 0.54   35%   19%   50%   +4% 1.86    0%
Blues / Bass              20    7.7    83%  0.00 0.00    0%   98%    0.0    10%    53%   27%   0.0  0.0  0.0  0.0  0.0   39.8   0.0   2.1  0.0 0.29   56%    5%    1%   -0% 1.86   93%
Blues / Chords            20   20.2    77%  3.20 0.00   10%   24%   35.7    18%    56%    0%   0.0  0.0  0.0  0.0  0.0   41.2   1.9   2.1  0.0 0.69   29%   24%   41%   -0% 1.86   93%
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    1%   3.7  3.9  0.5  2.4  0.0   56.9   2.0   6.2  1.8 0.28   25%    1%    2%  +28% 1.86    0%
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   59%   -2% 1.00    0%
Country / Bass            15    4.3    92%  0.00 0.00    0%    0%    0.0     9%    73%   23%   0.0  0.0  0.0  2.7  0.0   17.6   0.0   2.7  0.0 0.56   74%   20%    0%   +0% 1.00    0%
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%   80%   36%   -1% 1.00    0%
Country / Lead            15    3.6    58%  0.00 0.00    0%   32%    0.0    23%    77%    0%   2.1  3.6  0.3  2.9  0.0   91.9   0.0   4.5  1.6 0.18   18%    5%    0%  +44% 1.00    0%
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   34%  +11% 1.00    0%
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%    4%   -1% 1.00    0%
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    7.7    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%    2%   -2% 1.00    0%
Hard rock / Lead          20    7.3    82%  0.00 0.00    0%   19%    0.0    15%    55%    0%   0.2  2.2  0.5  3.2  0.0   26.8  -2.0   5.3  0.8 0.75   23%    0%   29%  +13% 1.00    9%
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%    1%   +1% 1.00    0%
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%    0%   +0% 1.00    0%
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    7.7    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%    1%   +0% 1.00    0%
Heavy metal / Lead        22    7.5    82%  0.00 0.00    0%   51%    0.0    12%    53%    5%   0.0  0.0  0.0  2.7  0.0   27.2  -3.0   8.3  0.6 0.44   24%    0%   78%   +7% 1.00    0%
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%   50%   +2% 1.11    0%
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   26.3   0.0   3.2  0.0 0.59    4%  100%    1%   +1% 1.11    0%
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    7.7     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   56%   +2% 1.11    0%
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%    0%  +25% 1.11    0%
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45   38%   42%    0%   -0% 2.26    0%
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%    4%   -1% 2.26    0%
Jazz / Chords             20    9.0    46%  3.00 0.00    0%    0%   35.7     8%    81%   10%   0.0  0.0  0.0  0.0  0.0    0.0  -3.1   7.2  1.6 0.41   27%   62%   25%   -1% 2.26    0%
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%    0%  +26% 2.26    0%
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   47%   +2% 1.00    0%
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   20.7   0.0   2.8  0.0 0.49   64%   62%    0%   +0% 1.00    0%
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   64%   +6% 1.00    0%
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28   25%   14%    0%  +29% 1.00    0%
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%    5%   +2% 1.00    0%
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%    0%   +0% 1.00    0%
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.7     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%    5%   +1% 1.00    0%
Punk / Lead               17    7.4    80%  0.00 0.00    0%   19%    0.0    13%    53%    0%   0.1  0.0  0.0  2.9  0.0   31.6  -5.0   6.6  0.8 0.63   15%    0%   27%   +9% 1.00    0%
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%    3%   -1% 1.42    0%
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.0   2.7   3.3  0.0 0.78   26%   17%    1%   -5% 1.42    0%
Soul / Chords             18   16.5    82%  2.44 0.00   34%    0%    7.7    16%    40%    0%   0.0  0.0  0.0  2.9  0.0    0.0   3.0   3.3  0.0 0.50   45%    0%   14%   +1% 1.42    0%
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16   17%   10%    0%  +23% 1.42    0%

ALL / Arp                170    7.6    89%  0.82 0.08    0%   48%    5.7    12%    57%   26%   0.0  0.0  0.0  0.0  0.1  223.2  -0.1   3.9  0.4 0.47   46%   34%   24%   +1% 1.30    0%
ALL / Bass               175    6.9    87%  0.00 0.00    0%   58%    0.0    10%    57%   32%   0.0  0.0  0.1  0.2  0.1   40.6  -0.7   2.9  0.0 0.46   32%   39%    1%   -1% 1.30   13%
ALL / Chords             175   16.9    73%  2.91 0.00   15%   29%   21.5    13%    56%   24%   0.0  0.0  0.0  0.3  0.0    4.7  -0.7   3.8  0.3 0.51   49%   52%   24%   -0% 1.30   13%
ALL / Lead               170    4.5    68%  0.00 0.00    0%   14%    0.0    14%    72%    3%   1.7  1.1  0.2  2.6  0.0   93.2  -0.1   5.7  1.4 0.39   19%   10%   16%  +22% 1.30    1%
```

Against the targets, new since review 4: Ambient lead sounding 88 % (85 or more) and arp 2.7 notes a bar (under 3); Hard rock, Punk and Heavy metal leads' hammer-ons 3.2, 2.9 and 2.7 per 8 bars; Soul chord hammers 2.9 (2 to 4); House chord stagger 7.7 ms (7 to 15), Punk 7.7 (5 to 12). Still outside or unmeasured: Country bass alternation 74 % (80), double stops unmeasured; Blues lead bends .6 a phrase (1 to 2); Ambient chord stagger 59.5 ms (60 to 100); the driven electrics' centroid against the amped recordings not measured since review 2.

### Worst ten, rebuilt

1. (B) Country's second cycle: the bass alternates root and fifth 74 % (target 80), double stops in the lead unmeasured and unwritten.
2. (A) Single Coil 19.96: partials 9.7 and attack 9.6 are the worst parts of any model; the driven presets' centroid against the amped recordings unmeasured since the amps.
3. (B) Blues' second cycle: the lead bends .6 a phrase (target 1 to 2, on chord tones); the chords' chk 10 %.
4. (A) Track A7, double tracking: the CPU of a second voice unmeasured, the decision not taken.
5. (B) Jazz's second cycle: the arp is p i m a at 8 even notes a bar, identical bars 45 %, velocity spread 9 %: a comper's fingerstyle varies the pattern.
6. (B) Pop's second cycle: the lead never bends (the budget rounds to 0 in four-bar phrases); the chords' pattern repeats every two bars only half the time.
7. (B) Ambient's second cycle: the chords' stagger 59.5 ms sits under the 60 to 100 target; the line's identical bars 27 %.
8. (A) 49 of 210 presets at the 1.5 ceiling (under a quarter now, still the largest group).
9. (A) The acoustic presets read 5 to 9 st darker than the FluidR3 acoustics on the preset bench (review 2): the presets' cutoffs, not the model.
10. (A) Twelve-String 11.7 to 12.1 % of a core against the 12 % line.

Track A: A1 to A6 and A8 built; A7 open. Style cycles so far: Soul 2, House 2, Hard rock 2, Heavy metal 3, Punk 2 (cycle 24 counted for the four it moved), Country 1, Pop 1, Blues 1, Jazz 1, Ambient 1. Quiet reviews: none yet (a review is quiet when its top three are the same items as the review before and nothing moved past a guard).

Plan: 26 (B) Country 2, 27 (A) Single Coil and the driven centroid, 28 (B) Blues 2, 29 (A) A7 decision and the ceiling, 30 review 6, 31 (B) Jazz 2, 32 (A) the acoustic presets' brightness, 33 (B) Pop 2, 34 (A) Twelve-String CPU, 35 review 7, 36 (B) Ambient 2, then the final deliverables once three reviews are quiet or the styles are all at two and the worst ten stops moving.

Checkpoint 5: `tapparsaw-1.13/checkpoints/Checkpoint 5 (cycle 25) - tunings, ambient, nylon and steel refits, riff leads, soul and house.mp3` (+ timings, 4:26): Ambient arp and lead, Hard rock lead, Soul chords, House chords (before 1.12.0, after now); bare Nylon and Steel E3 and E4 by the 1.12.0 and the current model bench; then the Tuning: a metal riff in D in standard tuning then drop D, a D chord from the keys in standard then DADGAD. Ledger copy `checkpoints/ledger-cycle25.md`.

## Review 6 (cycle 30, after 5cdd602)

Scores against the recordings, unchanged since review 5 (no model row changed in cycles 26 to 29): Nylon 18.26, Steel 16.29, Single Coil 19.96 (a three-round fit in cycle 27 reached 19.87 only: the model's attack and partials need a change of the model, not of its numbers), Jazz 16.31, Banjo 18.21. Biggest parts left: Single Coil partials 9.7 and attack 9.6, Nylon attack 9.8 and partials 9.0, Banjo noise 9.8, Jazz partials 8.7.

CPU, 16 notes held, bare model (this run shared the machine with the scores and the probe, so the numbers read .1 to 1.0 high; the Twelve-String reads 11.7 alone):

```
Nylon Guitar     7.6 % of a core with 16 notes
Steel Guitar     8.3 % of a core with 16 notes
Twelve-String   12.7 % of a core with 16 notes
Single Coil Guitar   7.7 % of a core with 16 notes
Banjo            6.3 % of a core with 16 notes
Mandolin        10.9 % of a core with 16 notes
```

Guitars presets at full velocity: 48 of 210 reach the 1.5 ceiling (49 at review 5); by velocity 30 at .9, 16 at .8, 9 at .7. Presets 1,263. Library 690 performances, 1,800 phrases. Parameters: Tuning (since cycle 21), nothing new. Amps: Crunch and Lead gain tripled (cycle 27); against the amped recordings the Lead presets' sustain centroid now sits within a semitone (British Crunch -0.7, Stacked Lead +0.7, Overdriven Lead -0.6 st), Crunch Rhythm -1.9 (was -6.1), Metal Rhythm +3.2 (was -5.8).

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -24.6 ( +6.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -17.4 ( +4.1) dB  ring    -3.4 (+19.9) dB  late    -8.9 (+23.6) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -28.7 ( -0.8) dB  ring   -23.0 ( +4.3) dB  late   -33.2 ( +9.0) dB  peak     1.2 ( -0.0)
c_Steel_Guitar               held   -23.4 ( +5.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.2 ( +0.1)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    15.4 ( -5.4) ms  centroid   906.6 (+132.0) Hz  halo   -38.4 ( -0.6)   -31.4 ( -3.4)   -15.3 ( -3.9) dB  late   -16.2 ( -3.6) dB  peak     0.3 ( -0.0)
n_Nylon_Guitar_6             attack    15.6 ( +0.1) ms  centroid  1014.2 (+160.2) Hz  halo   -36.3 ( +0.7)   -31.2 ( -2.3)   -15.4 ( -3.2) dB  late   -16.0 ( -3.1) dB  peak     0.6 ( -0.0)
n_Nylon_Guitar_9             attack    17.6 ( +5.2) ms  centroid  1112.4 (+178.2) Hz  halo   -34.9 ( +2.2)   -31.2 ( -1.3)   -15.6 ( -2.7) dB  late   -15.9 ( -3.0) dB  peak     0.9 ( +0.0)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2565.2 (+804.0) Hz  halo   -17.0 ( +7.0)   -21.4 ( +7.3)   -21.3 ( -6.0) dB  late     0.9 ( +6.4) dB  peak     0.4 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2719.9 (+711.2) Hz  halo   -16.3 ( +6.3)   -17.4 ( +6.3)   -23.0 ( -7.7) dB  late     1.3 ( +4.7) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2783.8 (+691.7) Hz  halo   -18.4 ( +7.1)   -19.5 ( +4.2)   -25.7 (-10.2) dB  late     1.4 ( +3.5) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1889.3 (+662.1) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.3 ( -0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2162.0 (+559.8) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.5 ( -0.1)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2432.9 (+468.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.8 ( -0.1)
p_Ambient_Arp                rms   -18.5 ( -2.2) dB  peak     1.1 ( -0.1)  crest    19.4 ( +1.7) dB  bar swing    11.9 ( +9.8) dB  last-first   -11.7 (-12.2) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    19.7 ( -2.6) dB  bar swing     7.4 ( -1.3) dB  last-first    -2.5 ( +0.6) dB
p_Ambient_Lead               rms   -25.2 ( -1.3) dB  peak     0.5 ( -0.1)  crest    18.8 ( +0.2) dB  bar swing     1.6 ( -0.2) dB  last-first     0.9 ( +0.7) dB
p_Blues_Arp                  rms   -15.0 ( +0.1) dB  peak     1.2 ( +0.0)  crest    16.3 ( +0.2) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( +0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -13.5 ( +0.2) dB  peak     1.5 ( +0.0)  crest    16.9 ( -0.1) dB  bar swing     0.6 ( -0.5) dB  last-first    -0.5 ( +0.3) dB
p_Blues_Lead                 rms   -19.9 ( +3.6) dB  peak     0.4 ( +0.0)  crest    12.8 ( -2.7) dB  bar swing     3.8 ( +0.5) dB  last-first    -2.7 ( +0.1) dB
p_Country_Arp                rms   -17.5 ( +0.1) dB  peak     1.0 ( +0.0)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.7 ( +0.2) dB  last-first    -1.1 ( -0.0) dB
p_Country_Chords             rms   -13.2 ( +0.7) dB  peak     1.4 ( +0.1)  crest    16.2 ( -0.4) dB  bar swing     2.8 ( +1.3) dB  last-first    -2.7 ( -1.7) dB
p_Country_Lead               rms   -26.0 ( +1.0) dB  peak     0.7 ( +0.2)  crest    22.7 ( +2.2) dB  bar swing     6.3 ( +0.3) dB  last-first    -5.9 ( -0.7) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -17.9 ( +0.1) dB  peak     0.4 ( -0.1)  crest     9.8 ( -1.8) dB  bar swing     0.3 ( -3.3) dB  last-first    -0.2 ( -1.5) dB
p_Hard_rock_Lead             rms   -18.1 ( +2.7) dB  peak     0.4 ( +0.0)  crest     9.3 ( -2.6) dB  bar swing     1.4 ( -1.3) dB  last-first     0.8 ( -1.1) dB
p_Heavy_metal_Arp            rms   -17.0 ( -2.0) dB  peak     0.6 ( -0.3)  crest    12.8 ( -1.5) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -18.6 ( -2.8) dB  peak     0.5 ( -0.3)  crest    12.2 ( -1.1) dB  bar swing     0.2 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -18.6 ( +2.0) dB  peak     0.4 ( +0.0)  crest     9.8 ( -1.7) dB  bar swing     0.5 ( +0.1) dB  last-first     0.2 ( +0.0) dB
p_House_Arp                  rms   -22.7 ( +0.2) dB  peak     0.8 ( -0.0)  crest    21.0 ( -0.3) dB  bar swing     5.6 ( +0.0) dB  last-first    -1.7 ( -0.2) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -19.2 ( +0.2) dB  peak     0.9 ( -0.1)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -20.0 ( +1.6) dB  peak     0.4 ( -0.0)  crest    12.1 ( -1.9) dB  bar swing     1.8 ( -0.3) dB  last-first    -0.0 ( -0.2) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -16.1 ( -1.5) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     3.8 ( -0.8) dB  last-first     3.2 ( +0.5) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.5 ( +0.0) dB  peak     1.4 ( +0.0)  crest    14.4 ( +0.1) dB  bar swing     2.9 ( -2.0) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.3 ( +1.9) dB  peak     0.3 ( +0.0)  crest    16.0 ( -1.2) dB  bar swing     6.0 ( -0.0) dB  last-first    -0.5 ( -0.5) dB
p_Punk_Arp                   rms   -16.9 ( +2.8) dB  peak     1.0 ( +0.2)  crest    17.2 ( -1.0) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.5 ( +0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.3 ( +0.6) dB  peak     0.5 ( -0.1)  crest    12.0 ( -2.3) dB  bar swing     1.2 ( -0.8) dB  last-first    -1.0 ( +0.9) dB
p_Punk_Lead                  rms   -16.8 ( +0.0) dB  peak     0.3 ( +0.0)  crest     7.6 ( +0.1) dB  bar swing     1.8 ( -0.2) dB  last-first    -0.2 ( -0.0) dB
p_Soul_Arp                   rms   -16.9 ( +0.4) dB  peak     1.0 ( -0.0)  crest    16.9 ( -0.5) dB  bar swing     3.0 ( -0.1) dB  last-first    -2.3 ( +0.2) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -18.0 ( -0.7) dB  peak     0.6 ( -0.4)  crest    13.4 ( -4.0) dB  bar swing     2.9 ( -0.8) dB  last-first     0.9 ( -0.6) dB
p_Soul_Lead                  rms   -24.5 ( +0.9) dB  peak     0.7 ( -0.0)  crest    20.9 ( -1.3) dB  bar swing     2.2 ( -0.1) dB  last-first     1.0 ( -0.1) dB
```

Performances (`/tmp/perfmeas`, per 8 bars; `dbl` = two picked strings at once):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 open rise swng turn  dbl
Ambient / Arp             10    2.7   100%  0.00 0.00    0%    0%    0.0    12%    83%   17%   0.0  0.0  0.0  0.0  1.4  604.7   1.5   1.6  0.0 0.32   40%   50%    0%  -16% 1.00    0%  0.0
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%    0%   -7% 1.00    0%  0.0
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%    0%   -6% 1.00    0%  0.0
Ambient / Lead            10    1.4    88%  0.00 0.00    0%    0%    0.0    14%    91%   27%   1.3  0.0  0.2  0.7  0.4  629.5   4.0   4.0  1.0 0.60   22%   47%    0%  +22% 1.00    0%  0.0
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.6   1.0   4.6  0.9 0.54   35%   19%   50%   +4% 1.86    0%  4.4
Blues / Bass              20    7.7    83%  0.00 0.00    0%   98%    0.0    10%    53%   27%   0.0  0.0  0.0  0.0  0.0   39.8   0.0   2.1  0.0 0.29   56%    5%    1%   -0% 1.86   93%  0.0
Blues / Chords            20   20.2    77%  3.20 0.00   10%   24%   35.7    18%    56%    0%   0.0  0.0  0.0  0.0  0.0   41.2   1.9   2.1  0.0 0.69   29%   24%   41%   -0% 1.86   93%  4.4
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    2%   3.0  6.2  0.5  2.5  0.0   70.0   2.0   6.2  1.8 0.31   20%    4%    1%  +27% 1.86    0%  0.0
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   59%   -2% 1.00    0%  9.9
Country / Bass            15    4.2    92%  0.00 0.00    0%    0%    0.0     9%    74%   33%   0.0  0.0  0.0  1.2  0.0   17.9   0.0   2.7  0.0 0.47   80%   20%    0%   +0% 1.00    0%  0.0
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%   80%   36%   -1% 1.00    0%  0.0
Country / Lead            15    4.1    58%  0.00 0.00    0%   27%    0.0    21%    77%    0%   3.5  3.2  0.5  3.2  0.0   88.9   0.0   4.5  1.5 0.31   16%    5%    0%  +40% 1.00    0%  3.5
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   34%  +11% 1.00    0%  0.0
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%    4%   -1% 1.00    0%  0.0
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    7.7    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%    2%   -2% 1.00    0%  0.0
Hard rock / Lead          20    7.3    82%  0.00 0.00    0%   19%    0.0    15%    55%    0%   0.2  2.2  0.5  3.2  0.0   26.8  -2.0   5.3  0.8 0.75   23%    0%   29%  +13% 1.00    9%  0.0
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%    1%   +1% 1.00    0%  0.0
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%    0%   +0% 1.00    0%  0.0
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    7.7    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%    1%   +0% 1.00    0%  0.0
Heavy metal / Lead        22    7.5    82%  0.00 0.00    0%   51%    0.0    12%    53%    5%   0.0  0.0  0.0  2.7  0.0   27.2  -3.0   8.3  0.6 0.44   24%    0%   78%   +7% 1.00    0%  0.0
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%   50%   +2% 1.11    0%  0.0
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   26.3   0.0   3.2  0.0 0.59    4%  100%    1%   +1% 1.11    0%  0.0
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    7.7     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   56%   +2% 1.11    0%  0.0
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%    0%  +25% 1.11    0%  0.0
Jazz / Arp                20    8.0   100%  0.00 0.00    0%    0%    0.0     9%    50%   45%   0.0  0.0  0.0  0.0  0.0  202.3   2.2   1.4  0.0 0.45   38%   42%    0%   -0% 2.26    0%  0.0
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%    4%   -1% 2.26    0%  0.0
Jazz / Chords             20    9.0    46%  3.00 0.00    0%    0%   35.7     8%    81%   10%   0.0  0.0  0.0  0.0  0.0    0.0  -3.1   7.2  1.6 0.41   27%   62%   25%   -1% 2.26    0%  0.0
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%    0%  +26% 2.26    0%  0.0
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   47%   +2% 1.00    0%  2.7
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   20.7   0.0   2.8  0.0 0.49   64%   62%    0%   +0% 1.00    0%  0.0
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   64%   +6% 1.00    0%  0.0
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.7  0.0  0.0  2.0  0.0  143.0   0.0   4.5  1.8 0.28   25%   14%    0%  +29% 1.00    0%  0.0
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%    5%   +2% 1.00    0%  0.0
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%    0%   +0% 1.00    0%  0.0
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.7     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%    5%   +1% 1.00    0%  0.0
Punk / Lead               17    7.4    80%  0.00 0.00    0%   19%    0.0    13%    53%    0%   0.1  0.0  0.0  2.9  0.0   31.6  -5.0   6.6  0.8 0.63   15%    0%   27%   +9% 1.00    0%  0.0
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%    3%   -1% 1.42    0%  0.0
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.0   2.7   3.3  0.0 0.78   26%   17%    1%   -5% 1.42    0%  1.6
Soul / Chords             18   16.5    82%  2.44 0.00   34%    0%    7.7    16%    40%    0%   0.0  0.0  0.0  2.9  0.0    0.0   3.0   3.3  0.0 0.50   45%    0%   14%   +1% 1.42    0%  0.0
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16   17%   10%    0%  +23% 1.42    0%  0.0

ALL / Arp                170    7.6    89%  0.82 0.08    0%   48%    5.7    12%    57%   26%   0.0  0.0  0.0  0.0  0.1  223.2  -0.1   3.9  0.4 0.47   46%   34%   24%   +1% 1.30    0%  1.6
ALL / Bass               175    6.9    87%  0.00 0.00    0%   58%    0.0    10%    57%   33%   0.0  0.0  0.1  0.1  0.1   40.6  -0.7   2.9  0.0 0.45   33%   39%    1%   -1% 1.30   13%  0.2
ALL / Chords             175   16.9    73%  2.91 0.00   15%   29%   21.5    13%    56%   24%   0.0  0.0  0.0  0.3  0.0    4.7  -0.7   3.8  0.3 0.51   49%   52%   24%   -0% 1.30   13%  0.5
ALL / Lead               170    4.5    68%  0.00 0.00    0%   13%    0.0    14%    72%    4%   1.7  1.3  0.3  2.6  0.0   94.5  -0.1   5.7  1.3 0.40   18%   10%   16%  +21% 1.30    1%  0.3
```

Against the targets, new since review 5: Country bass alternation 80 % (target 80) and double stops 3.5 per 8 bars in every Country lead; Blues lead bends 1.0 a phrase (1 to 2), 62 of 62 on chord tones; the driven presets' sustain within 2 st of the recordings but Metal Rhythm (+3.2, its bridge pickup and Tone .65). Still outside or unmeasured: Pop lead bends 0 (the budget rounds to 0 in four-bar phrases); Jazz arp identical bars 45 % and velocity spread 9 %; Ambient chord stagger 59.5 ms (60 to 100); Hard rock and Country bends on chord tones 66 and 52 % (no target set, the Blues rule of cycle 28 would apply); Twelve-String CPU at the 12 % line.

Checkpoint 6: `checkpoints/Checkpoint 6 (cycle 30) - amps that sustain, blues bends, country double stops, baritone.mp3` (+ timings, 2:26; before = cycle 25, after = cycle 29: Overdriven Lead at three velocities, Crunch Rhythm chord, Blues lead, Country lead and bass), ledger copy `checkpoints/ledger-cycle29.md`.

### Worst ten, rebuilt

1. (B) Jazz's second cycle: the arp is p i m a at 8.0 even notes a bar, sounding 100 %, identical bars 45 %, velocity spread 9 %: a comper's fingerstyle varies the pattern, drops notes and lets the thumb lead.
2. (A) Single Coil 19.96: partials 9.7 and attack 9.6 are the worst parts of any model and a fit cannot move them (19.87 after three rounds): the pickup's placement comb and the pick's attack need a change of model.
3. (B) Pop's second cycle: the lead never bends (budget 1 per 8 bars rounds to 0 in four-bar leads); the chords' two-bar repeat 50 %.
4. (A) The acoustic presets read 6 to 8 st darker than the FluidR3 acoustics at the attack on the preset bench (Nylon Guitar -6.3, Steel Guitar -6.4, Twelve String -8.1 st; the sustain within 3 st): the presets' cutoffs and equalizers, not the model (the bare models score 18.3 and 16.3).
5. (B) Ambient's second cycle: the chords' stagger 59.5 ms sits under the 60 to 100 target; the line's identical bars 27 %.
6. (A) Twelve-String 11.7 to 12.7 % of a core against the 12 % line.
7. (B) Hard rock and Country bends land on chord tones 66 and 52 % of the time (Blues 100 % since cycle 28, Soul 100 %).
8. (A) 48 of 210 presets at the 1.5 ceiling: under a quarter, the top of the force curve on a three-string hit; left as the hold's job unless a review finds it audible.
9. (A) Crunch Rhythm's halo in the sustain still 3 to 6 dB under the overdriven recording (-14.5/-17.4 vs -11.5/-11.4 dB at .4-.8 and .8-1.6 s) where the Lead amp's presets hold: the Crunch amp's sag .45 and power stage against a decaying string.
10. (A) Banjo noise 9.8, the largest single part after the single coil's, and Metal Rhythm's sustain centroid +3.2 st over the distortion recording.

Track A: A1 to A6 and A8 built; A7 decided against in cycle 29 (a second take is a whole voice). Style cycles so far: Soul 2, House 2, Hard rock 2, Heavy metal 3, Punk 2, Country 2, Blues 2, Pop 1, Jazz 1, Ambient 1. Quiet reviews: none (the top three were Country 2, Single Coil and Blues 2 at review 5; now Jazz 2, Single Coil and Pop 2). CI: 5cdd602's run 50963796273 queued at this review; it covers cycles 27 to 29 (76b58b8 and 0061d93 got no run of their own, see row 29).

Plan: 31 (B) Jazz 2, 32 (A) the acoustic presets' brightness, 33 (B) Pop 2, 34 (A) Twelve-String CPU, 35 review 7, 36 (B) Ambient 2, 37 (A) the single coil's attack and partials by a change of model, 38 (B) Hard rock and Country bends on chord tones, 39 (A) the Crunch amp's sustain, 40 review 8, then the final deliverables once three reviews are quiet or the quota ends.

## Review 7 (cycle 35, after d7e3971)

Scores against the recordings, unchanged since review 5 (no scored model row changed in cycles 31 to 34; the pair strings of cycle 34 are not among the five): Nylon 18.26, Steel 16.29, Single Coil 19.96, Jazz 16.31, Banjo 18.21. Biggest parts left: Single Coil partials 9.7 and attack 9.6, Nylon attack 9.8 and partials 9.0, Banjo noise 9.8, Jazz partials 8.7, Steel attack 8.1 (and the steel presets 6 st dark at the attack whatever their knobs, cycle 32).

CPU: the machine has been noisy since a restart during cycle 32 (the same build of the Steel Guitar reads 8 to 14 %), so the numbers below are three runs each of the committed engine before cycle 34 (`head`, 80c3811) and the current one, alternating; only the pair instruments changed:

```
Nylon Guitar        head  8.7 11.1 13.2   new 10.0 13.8 14.3
Steel Guitar        head 14.4 12.4  9.8   new  9.0 12.4 11.9
Twelve-String       head 16.7 13.5 14.7   new 12.8 12.0 11.8   (six more runs in row 34: medians 17.9 -> 12.6)
Single Coil Guitar  head 11.5 12.1  9.3   new 12.2 13.4 12.1
Banjo               head  7.9  7.9  9.8   new 10.2  8.5  8.8
Mandolin            head 14.4 13.1 10.5   new 12.1  9.7 12.1   (row 34: medians 14.4 -> 10.8)
```

At review 6's machine speed (Nylon 7.6, Steel 8.3) the Twelve-String would read about 8 to 9 % of a core, under the 12 % line.

Guitars presets at full velocity: 45 of 210 reach the 1.5 ceiling (48 at review 6). Presets 1,263. Library 690 performances, 1,800 phrases. Parameters: nothing new since Tuning.

The electric and acoustic presets through their chains against the recordings (`ampcmp.py`, attack and .4 s centroid in semitones, halo at .15-.4, .4-.8 and .8-1.6 s):

```
Clean Single Coil      vs electric_guitar_clean centroid  +0.1  +1.1 st  halo real -22.3 -27.9 -29.3 preset -24.8 -28.9 -26.3  even/odd real  -0.6 preset  +0.9 dB
Compressed Country     vs electric_guitar_clean centroid  +1.2  +2.6 st  halo real -22.3 -27.9 -29.3 preset -22.4 -27.0 -27.5  even/odd real  -0.6 preset  +0.6 dB
British Crunch         vs overdriven_guitar   centroid  +2.2  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.1 -12.8 -14.3  even/odd real  -0.1 preset  +0.8 dB
Stacked Lead           vs distortion_guitar   centroid  +0.4  +0.7 st  halo real -12.2 -12.0 -14.5 preset -13.2 -13.7 -14.3  even/odd real  -2.0 preset  +0.8 dB
Jazz Hollow Body       vs electric_guitar_jazz centroid  -1.1  +0.2 st  halo real -19.9 -25.5 -29.6 preset -29.8 -34.8 -28.2  even/odd real  +1.1 preset  +1.4 dB
Twelve-String Chime    vs acoustic_guitar_steel centroid  -6.6  -1.7 st  halo real -21.6 -28.1 -31.8 preset -18.5 -22.1 -25.9  even/odd real  +4.5 preset  +7.9 dB
Fingerstyle Steel      vs acoustic_guitar_steel centroid  -7.7  -0.8 st  halo real -21.6 -28.1 -31.8 preset -24.2 -23.9 -22.0  even/odd real  +4.5 preset  +4.2 dB
Studio Nylon           vs acoustic_guitar_nylon centroid  -3.2  +1.3 st  halo real -28.4 -33.8 -31.1 preset -28.7 -31.9 -30.3  even/odd real  +5.0 preset  +3.0 dB
Steel Guitar           vs acoustic_guitar_steel centroid  -6.4  -0.5 st  halo real -21.6 -28.1 -31.8 preset -23.2 -23.1 -21.6  even/odd real  +4.5 preset  +4.3 dB
Nylon Guitar           vs acoustic_guitar_nylon centroid  -2.7  +0.0 st  halo real -28.4 -33.8 -31.1 preset -27.2 -29.8 -29.3  even/odd real  +5.0 preset  +3.4 dB
Twelve String          vs acoustic_guitar_steel centroid  -8.3  -2.7 st  halo real -21.6 -28.1 -31.8 preset -18.2 -22.0 -26.2  even/odd real  +4.5 preset  +8.9 dB
Single Coil Clean      vs electric_guitar_clean centroid  -0.6  +0.2 st  halo real -22.3 -27.9 -29.3 preset -25.7 -30.1 -27.2  even/odd real  -0.6 preset  +1.0 dB
Humbucker Clean        vs electric_guitar_clean centroid  -2.0  -0.6 st  halo real -22.3 -27.9 -29.3 preset -26.8 -32.5 -26.8  even/odd real  -0.6 preset  +1.3 dB
Jazz Box Ballad        vs electric_guitar_jazz centroid  -3.2  -1.9 st  halo real -19.9 -25.5 -29.6 preset -31.6 -36.7 -29.7  even/odd real  +1.1 preset  +1.8 dB
Overdriven Lead        vs overdriven_guitar   centroid  +2.1  -0.6 st  halo real -10.7 -11.5 -11.4 preset -11.5 -12.0 -12.5  even/odd real  -0.1 preset  +0.2 dB
Crunch Rhythm          vs overdriven_guitar   centroid  +1.8  -1.9 st  halo real -10.7 -11.5 -11.4 preset -12.9 -14.5 -17.4  even/odd real  -0.1 preset  +0.9 dB
Metal Rhythm           vs distortion_guitar   centroid  +3.0  +3.2 st  halo real -12.2 -12.0 -14.5 preset -11.0 -11.0 -12.0  even/odd real  -2.0 preset  +0.5 dB
Overdriven Single Coil vs distortion_guitar   centroid  +2.9  +2.0 st  halo real -12.2 -12.0 -14.5 preset -12.6 -14.4 -19.1  even/odd real  -2.0 preset  -0.7 dB
```

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -24.6 ( +6.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     1.1 ( +0.0)
c_Crunch_Rhythm              held   -17.4 ( +4.1) dB  ring    -3.4 (+19.9) dB  late    -8.9 (+23.6) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -31.4 ( -3.5) dB  ring   -20.0 ( +7.2) dB  late   -31.2 (+10.9) dB  peak     1.4 ( +0.2)
c_Steel_Guitar               held   -23.4 ( +5.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.2 ( +0.1)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    19.2 ( -1.7) ms  centroid  1099.3 (+324.7) Hz  halo   -36.1 ( +1.6)   -31.4 ( -3.4)   -15.3 ( -3.9) dB  late   -16.5 ( -3.8) dB  peak     0.2 ( -0.1)
n_Nylon_Guitar_6             attack    17.0 ( +1.5) ms  centroid  1232.3 (+378.4) Hz  halo   -34.3 ( +2.7)   -30.3 ( -1.4)   -15.0 ( -2.8) dB  late   -16.7 ( -3.8) dB  peak     0.5 ( -0.1)
n_Nylon_Guitar_9             attack    13.7 ( +1.2) ms  centroid  1363.7 (+429.5) Hz  halo   -31.9 ( +5.2)   -30.0 ( -0.2)   -15.7 ( -2.8) dB  late   -16.0 ( -3.1) dB  peak     0.7 ( -0.2)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2565.2 (+804.0) Hz  halo   -17.0 ( +7.0)   -21.4 ( +7.3)   -21.3 ( -6.0) dB  late     0.9 ( +6.4) dB  peak     0.4 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2719.9 (+711.2) Hz  halo   -16.3 ( +6.3)   -17.4 ( +6.3)   -23.0 ( -7.7) dB  late     1.3 ( +4.7) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2783.8 (+691.7) Hz  halo   -18.4 ( +7.1)   -19.5 ( +4.2)   -25.7 (-10.2) dB  late     1.4 ( +3.5) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1889.3 (+662.1) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.3 ( -0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2162.0 (+559.8) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.5 ( -0.1)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2432.9 (+468.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.8 ( -0.1)
p_Ambient_Arp                rms   -18.5 ( -2.2) dB  peak     1.1 ( -0.1)  crest    19.4 ( +1.7) dB  bar swing    11.9 ( +9.8) dB  last-first   -11.7 (-12.2) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    19.7 ( -2.6) dB  bar swing     7.4 ( -1.3) dB  last-first    -2.5 ( +0.6) dB
p_Ambient_Lead               rms   -25.2 ( -1.3) dB  peak     0.5 ( -0.1)  crest    18.8 ( +0.2) dB  bar swing     1.6 ( -0.2) dB  last-first     0.9 ( +0.7) dB
p_Blues_Arp                  rms   -15.0 ( +0.1) dB  peak     1.2 ( +0.0)  crest    16.3 ( +0.2) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( +0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -13.5 ( +0.2) dB  peak     1.5 ( +0.0)  crest    16.9 ( -0.1) dB  bar swing     0.6 ( -0.5) dB  last-first    -0.5 ( +0.3) dB
p_Blues_Lead                 rms   -19.9 ( +3.6) dB  peak     0.4 ( +0.0)  crest    12.8 ( -2.7) dB  bar swing     3.8 ( +0.5) dB  last-first    -2.7 ( +0.1) dB
p_Country_Arp                rms   -17.5 ( +0.1) dB  peak     1.0 ( +0.0)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.7 ( +0.2) dB  last-first    -1.1 ( -0.0) dB
p_Country_Chords             rms   -13.2 ( +0.7) dB  peak     1.4 ( +0.1)  crest    16.2 ( -0.4) dB  bar swing     2.8 ( +1.3) dB  last-first    -2.7 ( -1.7) dB
p_Country_Lead               rms   -26.0 ( +1.0) dB  peak     0.7 ( +0.2)  crest    22.7 ( +2.2) dB  bar swing     6.3 ( +0.3) dB  last-first    -5.9 ( -0.7) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -17.9 ( +0.1) dB  peak     0.4 ( -0.1)  crest     9.8 ( -1.8) dB  bar swing     0.3 ( -3.3) dB  last-first    -0.2 ( -1.5) dB
p_Hard_rock_Lead             rms   -18.1 ( +2.7) dB  peak     0.4 ( +0.0)  crest     9.3 ( -2.6) dB  bar swing     1.4 ( -1.3) dB  last-first     0.8 ( -1.1) dB
p_Heavy_metal_Arp            rms   -17.0 ( -2.0) dB  peak     0.6 ( -0.3)  crest    12.8 ( -1.5) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -18.6 ( -2.8) dB  peak     0.5 ( -0.3)  crest    12.2 ( -1.1) dB  bar swing     0.2 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -18.6 ( +2.0) dB  peak     0.4 ( +0.0)  crest     9.8 ( -1.7) dB  bar swing     0.5 ( +0.1) dB  last-first     0.2 ( +0.0) dB
p_House_Arp                  rms   -25.1 ( -2.2) dB  peak     0.6 ( -0.2)  crest    20.9 ( -0.4) dB  bar swing     5.6 ( +0.0) dB  last-first    -1.6 ( -0.1) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -19.2 ( +0.2) dB  peak     0.9 ( -0.1)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -21.5 ( +0.1) dB  peak     0.4 ( -0.0)  crest    13.6 ( -0.3) dB  bar swing     3.7 ( +1.6) dB  last-first    -0.4 ( -0.6) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -15.7 ( -1.2) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     4.4 ( -0.3) dB  last-first     3.8 ( +1.1) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.5 ( +0.0) dB  peak     1.4 ( +0.0)  crest    14.4 ( +0.1) dB  bar swing     2.9 ( -2.0) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.3 ( +1.9) dB  peak     0.3 ( +0.0)  crest    15.8 ( -1.3) dB  bar swing     6.4 ( +0.3) dB  last-first    -0.3 ( -0.3) dB
p_Punk_Arp                   rms   -16.9 ( +2.8) dB  peak     1.0 ( +0.2)  crest    17.2 ( -1.0) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.5 ( +0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.3 ( +0.6) dB  peak     0.5 ( -0.1)  crest    12.0 ( -2.3) dB  bar swing     1.2 ( -0.8) dB  last-first    -1.0 ( +0.9) dB
p_Punk_Lead                  rms   -16.8 ( +0.0) dB  peak     0.3 ( +0.0)  crest     7.6 ( +0.1) dB  bar swing     1.8 ( -0.2) dB  last-first    -0.2 ( -0.0) dB
p_Soul_Arp                   rms   -19.4 ( -2.1) dB  peak     0.8 ( -0.2)  crest    17.2 ( -0.1) dB  bar swing     2.8 ( -0.4) dB  last-first    -2.0 ( +0.5) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -18.0 ( -0.7) dB  peak     0.6 ( -0.4)  crest    13.4 ( -4.0) dB  bar swing     2.9 ( -0.8) dB  last-first     0.9 ( -0.6) dB
p_Soul_Lead                  rms   -24.5 ( +0.9) dB  peak     0.7 ( -0.0)  crest    20.9 ( -1.3) dB  bar swing     2.2 ( -0.1) dB  last-first     1.0 ( -0.1) dB
```

Performances (`/tmp/perfmeas`, per 8 bars; `rep2r` = the two-bar repeat by rhythm alone, `dbl` = two picked strings at once):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 rep2r open rise swng turn  dbl
Ambient / Arp             10    2.7   100%  0.00 0.00    0%    0%    0.0    12%    83%   17%   0.0  0.0  0.0  0.0  1.4  604.7   1.5   1.6  0.0 0.32   40%   50%   68%    0%  -16% 1.00    0%  0.0
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%   57%    0%   -7% 1.00    0%  0.0
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   59.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%   58%    0%   -6% 1.00    0%  0.0
Ambient / Lead            10    1.4    88%  0.00 0.00    0%    0%    0.0    14%    91%   27%   1.3  0.0  0.2  0.7  0.4  629.5   4.0   4.0  1.0 0.60   22%   47%   67%    0%  +22% 1.00    0%  0.0
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.6   1.0   4.6  0.9 0.54   35%   19%   37%   50%   +4% 1.86    0%  4.4
Blues / Bass              20    7.7    83%  0.00 0.00    0%   98%    0.0    10%    53%   27%   0.0  0.0  0.0  0.0  0.0   39.8   0.0   2.1  0.0 0.29   56%    5%   43%    1%   -0% 1.86   93%  0.0
Blues / Chords            20   20.2    77%  3.20 0.00   10%   24%   35.7    18%    56%    0%   0.0  0.0  0.0  0.0  0.0   41.2   1.9   2.1  0.0 0.69   29%   24%   24%   41%   -0% 1.86   93%  4.4
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    14%    82%    2%   3.0  6.2  0.5  2.5  0.0   70.0   2.0   6.2  1.8 0.31   20%    4%    5%    1%  +27% 1.86    0%  0.0
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   20%   59%   -2% 1.00    0%  9.9
Country / Bass            15    4.2    92%  0.00 0.00    0%    0%    0.0     9%    74%   33%   0.0  0.0  0.0  1.2  0.0   17.9   0.0   2.7  0.0 0.47   80%   20%   75%    0%   +0% 1.00    0%  0.0
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%   80%   80%   36%   -1% 1.00    0%  0.0
Country / Lead            15    4.1    58%  0.00 0.00    0%   27%    0.0    21%    77%    0%   3.5  3.2  0.5  3.2  0.0   88.9   0.0   4.5  1.5 0.31   16%    5%    5%    0%  +40% 1.00    0%  3.5
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   68%   34%  +11% 1.00    0%  0.0
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%   86%    4%   -1% 1.00    0%  0.0
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    7.7    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%   55%    2%   -2% 1.00    0%  0.0
Hard rock / Lead          20    7.3    82%  0.00 0.00    0%   19%    0.0    15%    55%    0%   0.2  2.2  0.5  3.2  0.0   26.8  -2.0   5.3  0.8 0.75   23%    0%    5%   29%  +13% 1.00    9%  0.0
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%   86%    1%   +1% 1.00    0%  0.0
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%   71%    0%   +0% 1.00    0%  0.0
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    7.7    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%   57%    1%   +0% 1.00    0%  0.0
Heavy metal / Lead        22    7.5    82%  0.00 0.00    0%   51%    0.0    12%    53%    5%   0.0  0.0  0.0  2.7  0.0   27.2  -3.0   8.3  0.6 0.44   24%    0%    7%   78%   +7% 1.00    0%  0.0
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%    0%   50%   +2% 1.11    0%  0.0
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   26.3   0.0   3.2  0.0 0.59    4%  100%  100%    1%   +1% 1.11    0%  0.0
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    7.7     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   50%   56%   +2% 1.11    0%  0.0
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%   21%    0%  +25% 1.11    0%  0.0
Jazz / Arp                20    6.4   100%  0.00 0.00    0%    0%    0.0    13%    70%   19%   0.0  0.0  0.0  0.0  0.0  328.7   1.5   1.4  0.0 0.35   39%    1%    8%    2%   +5% 2.26    0% 10.1
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%  100%    4%   -1% 2.26    0%  0.0
Jazz / Chords             20    9.0    46%  3.00 0.00    0%    0%   35.7     8%    81%   10%   0.0  0.0  0.0  0.0  0.0    0.0  -3.1   7.2  1.6 0.41   27%   62%   69%   25%   -1% 2.26    0%  0.0
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%   20%    0%  +26% 2.26    0%  0.0
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   14%   47%   +2% 1.00    0%  2.7
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   20.7   0.0   2.8  0.0 0.49   64%   62%  100%    0%   +0% 1.00    0%  0.0
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   50%   64%   +6% 1.00    0%  0.0
Pop / Lead                12    2.7    58%  0.00 0.00    0%    0%    0.0    12%    83%    0%   2.5  1.2  0.0  1.7  0.0  119.5   0.0   4.7  1.8 0.33   24%    7%    7%    0%  +27% 1.00    0%  0.0
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%   55%    5%   +2% 1.00    0%  0.0
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%  100%    0%   +0% 1.00    0%  0.0
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.7     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%   65%    5%   +1% 1.00    0%  0.0
Punk / Lead               17    7.4    80%  0.00 0.00    0%   19%    0.0    13%    53%    0%   0.1  0.0  0.0  2.9  0.0   31.6  -5.0   6.6  0.8 0.63   15%    0%    0%   27%   +9% 1.00    0%  0.0
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%   60%    3%   -1% 1.42    0%  0.0
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.0   2.7   3.3  0.0 0.78   26%   17%   25%    1%   -5% 1.42    0%  1.6
Soul / Chords             18   16.5    82%  2.44 0.00   34%    0%    7.7    16%    40%    0%   0.0  0.0  0.0  2.9  0.0    0.0   3.0   3.3  0.0 0.50   45%    0%    0%   14%   +1% 1.42    0%  0.0
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.2  0.0   80.9   3.0   4.2  1.6 0.16   17%   10%   10%    0%  +23% 1.42    0%  0.0

ALL / Arp                170    7.4    89%  0.82 0.08    0%   48%    5.7    12%    59%   21%   0.0  0.0  0.0  0.0  0.1  238.1  -0.1   3.9  0.4 0.46   46%   26%   38%   25%   +2% 1.30    0%  2.8
ALL / Bass               175    6.9    87%  0.00 0.00    0%   58%    0.0    10%    57%   33%   0.0  0.0  0.1  0.1  0.1   40.6  -0.7   2.9  0.0 0.45   33%   39%   78%    1%   -1% 1.30   13%  0.2
ALL / Chords             175   16.9    73%  2.91 0.00   15%   29%   21.5    13%    56%   24%   0.0  0.0  0.0  0.3  0.0    4.7  -0.7   3.8  0.3 0.51   49%   52%   53%   24%   -0% 1.30   13%  0.5
ALL / Lead               170    4.5    67%  0.00 0.00    0%   13%    0.0    14%    72%    4%   1.7  1.4  0.3  2.6  0.0   92.8  -0.1   5.7  1.3 0.41   18%   10%   15%   16%  +21% 1.30    1%  0.3
```

Against the targets, new since review 6: Jazz arp identical bars 19 % (was 45), 6.4 notes a bar, velocity spread 13 %, pinches 10 per 8 bars; Pop lead bends 1.2 per 8 bars, one in each four-bar lead and all on chord tones (was none); Nylon Guitar within 3 st of the nylon recording at the attack and on it in the sustain (was -6.3 and -2.9); Twelve-String CPU a quarter off. Still outside or unmeasured: Ambient chord stagger 59.5 ms (60 to 100) and the line's identical bars 27 %; Hard rock and Country bends on chord tones 66 and 52 %; Metal Rhythm's sustain +3.2 st over the distortion recording; the steel presets' attack 6 st dark (the model); Studio Nylon 8 dB under the other nylons on the chord bench.

Checkpoint 7: `checkpoints/Checkpoint 7 (cycle 35) - jazz fingerstyle, nylon nails, pop bends.mp3` (+ timings, 1:36; before = cycle 29, after = cycle 34: Jazz arp, Nylon Guitar at three velocities and as a chord, Pop lead), ledger copy `checkpoints/ledger-cycle34.md`.

### Worst ten, rebuilt

1. (B) Ambient's second cycle: the chords' stagger 59.5 ms sits under the 60 to 100 target; the line's identical bars 27 %, the only style still at one cycle.
2. (A) The pick's attack in the model: Single Coil 19.96 with attack 9.6 and partials 9.7 (a fit cannot move them, cycle 27), and the steel presets 5 to 6 st dark at the attack against the recording whatever Pick and Position do (cycle 32): the pick transient and the first 50 ms of the string, for a change of model rather than of numbers.
3. (B) Hard rock and Country bends land on chord tones 66 and 52 % of the time (Blues and Pop 100 % since cycles 28 and 33).
4. (A) The level tool's nylon reading: `finish_14 --level` and the chord bench disagree by 8 dB on nylon presets (cycle 32); Studio Nylon, levelled by the tool, sits at -25.3 dB RMS on the chord bench against -15 to -19 for the other nylons.
5. (A) Crunch Rhythm's halo in the sustain 3 to 6 dB under the overdriven recording (-14.5/-17.4 vs -11.5/-11.4 dB) where the Lead amp's presets hold: the Crunch amp's sag .45 and power stage against a decaying string.
6. (A) Metal Rhythm's sustain centroid +3.2 st over the distortion recording (bridge pickup .9, Tone .65).
7. (B) Soul chords never repeat a two-bar pattern (rep2 and rep2r 0 %): every bar's ghosts are rolled afresh; a comper repeats.
8. (A) 45 of 210 presets at the 1.5 ceiling: under a quarter, the top of the force curve on a three-string hit; left as the hold's job.
9. (A) Banjo noise 9.8, the largest single part after the pick attacks.
10. (B) Blues chords' chk 10 % and House chords sounding 28 %: the muted styles' balance of chk against ringing hits, no target set.

Track A: A1 to A6 and A8 built; A7 decided against (cycle 29). Style cycles so far: Soul 2, House 2, Hard rock 2, Heavy metal 3, Punk 2, Country 2, Blues 2, Pop 2, Jazz 2, Ambient 1. Quiet reviews: none (review 6's top three were Jazz 2, Single Coil and Pop 2; now Ambient 2, the pick's attack and the Hard rock and Country bends). Each cycle removes an item from the top three, so a review turns quiet only once what is left is decided against or beyond a cycle; the run otherwise ends on the quota. CI: 4dfd0c9 (cycle 31) passed; 86a019f's and 8cda3da's runs were cancelled by the next push each (the workflow cancels a run in progress when a newer commit arrives); d7e3971's run 50972039416's successor covers cycles 32 to 34.

Plan: 36 (B) Ambient 2, 37 (A) the pick's attack in the model (steel and single coil), 38 (B) Hard rock and Country bends on chord tones, 39 (A) the level tool's nylon reading and Studio Nylon, 40 review 8, 41 (B) Soul 3 (a two-bar pattern), 42 (A) the Crunch amp's sustain, 43 (B) Blues and House chk balance, 44 (A) Metal Rhythm, 45 review 9, then the final deliverables once three reviews are quiet or the quota ends.

## Review 8 (cycle 40, after 055a318)

Scores against the recordings, unchanged since review 5: Nylon 18.26, Steel 16.29, Single Coil 19.96, Jazz 16.31, Banjo 18.21. Cycles 36 to 39 changed performances, the strum stagger and preset trims; the one change to a model (cycle 37) was reverted. CPU not measured again: no engine code that runs per sample changed since review 7.

Levels: 10 of 210 Guitars presets reach the 1.5 ceiling at full velocity (45 at review 7). Chord bench medians: nylon -18.4, steel -18.3, twelve-string -18.0, parlour -17.5, ukulele -20.5, banjo -20.4, mandolin -21.4, electrics -18.0 dB RMS. Pianos were not compared.

The presets through their chains against the recordings (`ampcmp.py`); only Studio Nylon moved (.4 s centroid +1.3 to -0.0 st):

```
Clean Single Coil      vs electric_guitar_clean centroid  +0.1  +1.1 st  halo real -22.3 -27.9 -29.3 preset -24.8 -28.9 -26.3  even/odd real  -0.6 preset  +0.9 dB
Compressed Country     vs electric_guitar_clean centroid  +1.2  +2.6 st  halo real -22.3 -27.9 -29.3 preset -22.4 -27.0 -27.5  even/odd real  -0.6 preset  +0.6 dB
British Crunch         vs overdriven_guitar   centroid  +2.2  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.1 -12.8 -14.3  even/odd real  -0.1 preset  +0.8 dB
Stacked Lead           vs distortion_guitar   centroid  +0.4  +0.7 st  halo real -12.2 -12.0 -14.5 preset -13.2 -13.7 -14.3  even/odd real  -2.0 preset  +0.8 dB
Jazz Hollow Body       vs electric_guitar_jazz centroid  -1.1  +0.2 st  halo real -19.9 -25.5 -29.6 preset -29.8 -34.8 -28.2  even/odd real  +1.1 preset  +1.4 dB
Twelve-String Chime    vs acoustic_guitar_steel centroid  -6.6  -1.7 st  halo real -21.6 -28.1 -31.8 preset -18.5 -22.1 -25.9  even/odd real  +4.5 preset  +7.9 dB
Fingerstyle Steel      vs acoustic_guitar_steel centroid  -7.7  -0.8 st  halo real -21.6 -28.1 -31.8 preset -24.2 -23.9 -22.0  even/odd real  +4.5 preset  +4.2 dB
Studio Nylon           vs acoustic_guitar_nylon centroid  -3.3  -0.0 st  halo real -28.4 -33.8 -31.1 preset -28.7 -31.9 -30.4  even/odd real  +5.0 preset  +3.0 dB
Steel Guitar           vs acoustic_guitar_steel centroid  -6.4  -0.5 st  halo real -21.6 -28.1 -31.8 preset -23.2 -23.1 -21.6  even/odd real  +4.5 preset  +4.3 dB
Nylon Guitar           vs acoustic_guitar_nylon centroid  -2.7  +0.3 st  halo real -28.4 -33.8 -31.1 preset -27.2 -29.8 -29.3  even/odd real  +5.0 preset  +3.4 dB
Twelve String          vs acoustic_guitar_steel centroid  -8.3  -2.7 st  halo real -21.6 -28.1 -31.8 preset -18.2 -22.0 -26.2  even/odd real  +4.5 preset  +8.9 dB
Single Coil Clean      vs electric_guitar_clean centroid  -0.6  +0.2 st  halo real -22.3 -27.9 -29.3 preset -25.7 -30.1 -27.2  even/odd real  -0.6 preset  +1.0 dB
Humbucker Clean        vs electric_guitar_clean centroid  -2.0  -0.6 st  halo real -22.3 -27.9 -29.3 preset -26.8 -32.5 -26.8  even/odd real  -0.6 preset  +1.3 dB
Jazz Box Ballad        vs electric_guitar_jazz centroid  -3.2  -1.9 st  halo real -19.9 -25.5 -29.6 preset -31.6 -36.7 -29.7  even/odd real  +1.1 preset  +1.8 dB
Overdriven Lead        vs overdriven_guitar   centroid  +2.1  -0.6 st  halo real -10.7 -11.5 -11.4 preset -11.5 -12.0 -12.5  even/odd real  -0.1 preset  +0.2 dB
Crunch Rhythm          vs overdriven_guitar   centroid  +1.8  -1.9 st  halo real -10.7 -11.5 -11.4 preset -12.9 -14.5 -17.4  even/odd real  -0.1 preset  +0.9 dB
Metal Rhythm           vs distortion_guitar   centroid  +3.0  +3.2 st  halo real -12.2 -12.0 -14.5 preset -11.0 -11.0 -12.0  even/odd real  -2.0 preset  +0.5 dB
Overdriven Single Coil vs distortion_guitar   centroid  +2.9  +2.0 st  halo real -12.2 -12.0 -14.5 preset -12.6 -14.4 -19.1  even/odd real  -2.0 preset  -0.7 dB
```

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -30.6 ( +0.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     0.9 ( -0.2)
c_Crunch_Rhythm              held   -17.4 ( +4.1) dB  ring    -3.4 (+19.9) dB  late    -8.9 (+23.6) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -32.9 ( -5.0) dB  ring   -20.0 ( +7.2) dB  late   -31.2 (+10.9) dB  peak     1.3 ( +0.1)
c_Steel_Guitar               held   -23.4 ( +5.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.2 ( +0.1)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    19.2 ( -1.7) ms  centroid  1105.6 (+331.1) Hz  halo   -36.1 ( +1.6)   -31.4 ( -3.4)   -15.3 ( -3.9) dB  late   -16.5 ( -3.8) dB  peak     0.2 ( -0.1)
n_Nylon_Guitar_6             attack    17.0 ( +1.5) ms  centroid  1234.8 (+380.9) Hz  halo   -34.3 ( +2.7)   -30.3 ( -1.4)   -15.0 ( -2.8) dB  late   -16.7 ( -3.8) dB  peak     0.4 ( -0.2)
n_Nylon_Guitar_9             attack    13.7 ( +1.2) ms  centroid  1365.2 (+431.0) Hz  halo   -31.9 ( +5.2)   -30.0 ( -0.2)   -15.7 ( -2.8) dB  late   -16.0 ( -3.1) dB  peak     0.6 ( -0.3)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2565.2 (+804.0) Hz  halo   -17.0 ( +7.0)   -21.4 ( +7.3)   -21.3 ( -6.0) dB  late     0.9 ( +6.4) dB  peak     0.4 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2719.9 (+711.2) Hz  halo   -16.3 ( +6.3)   -17.4 ( +6.3)   -23.0 ( -7.7) dB  late     1.3 ( +4.7) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2783.8 (+691.7) Hz  halo   -18.4 ( +7.1)   -19.5 ( +4.2)   -25.7 (-10.2) dB  late     1.4 ( +3.5) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1889.3 (+662.1) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.3 ( -0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2162.0 (+559.8) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.5 ( -0.1)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2432.9 (+468.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.8 ( -0.1)
p_Ambient_Arp                rms   -22.9 ( -6.6) dB  peak     0.7 ( -0.5)  crest    19.9 ( +2.2) dB  bar swing    12.1 (+10.0) dB  last-first   -11.9 (-12.4) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    20.0 ( -2.4) dB  bar swing     6.9 ( -1.7) dB  last-first    -2.8 ( +0.3) dB
p_Ambient_Lead               rms   -23.8 ( +0.1) dB  peak     0.5 ( -0.1)  crest    17.5 ( -1.2) dB  bar swing     3.0 ( +1.2) dB  last-first    -0.6 ( -0.8) dB
p_Blues_Arp                  rms   -19.2 ( -4.1) dB  peak     0.8 ( -0.3)  crest    17.3 ( +1.3) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( -0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -17.6 ( -3.8) dB  peak     1.2 ( -0.3)  crest    19.1 ( +2.0) dB  bar swing     1.5 ( +0.5) dB  last-first    -1.5 ( -0.7) dB
p_Blues_Lead                 rms   -19.3 ( +4.2) dB  peak     0.4 ( +0.0)  crest    12.2 ( -3.3) dB  bar swing     4.2 ( +0.9) dB  last-first    -3.8 ( -1.0) dB
p_Country_Arp                rms   -22.0 ( -4.4) dB  peak     0.6 ( -0.4)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.7 ( +0.2) dB  last-first    -1.1 ( -0.0) dB
p_Country_Chords             rms   -18.3 ( -4.4) dB  peak     1.1 ( -0.3)  crest    18.7 ( +2.2) dB  bar swing     3.4 ( +1.9) dB  last-first    -3.4 ( -2.3) dB
p_Country_Lead               rms   -26.0 ( +1.0) dB  peak     0.7 ( +0.2)  crest    22.7 ( +2.2) dB  bar swing     6.3 ( +0.3) dB  last-first    -5.9 ( -0.7) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -17.9 ( +0.1) dB  peak     0.4 ( -0.1)  crest     9.8 ( -1.8) dB  bar swing     0.3 ( -3.3) dB  last-first    -0.2 ( -1.5) dB
p_Hard_rock_Lead             rms   -18.1 ( +2.7) dB  peak     0.4 ( +0.0)  crest     9.3 ( -2.6) dB  bar swing     1.4 ( -1.3) dB  last-first     0.8 ( -1.1) dB
p_Heavy_metal_Arp            rms   -17.0 ( -2.0) dB  peak     0.6 ( -0.3)  crest    12.8 ( -1.5) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -18.6 ( -2.8) dB  peak     0.5 ( -0.3)  crest    12.2 ( -1.1) dB  bar swing     0.2 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -18.6 ( +2.0) dB  peak     0.4 ( +0.0)  crest     9.8 ( -1.7) dB  bar swing     0.5 ( +0.1) dB  last-first     0.2 ( +0.0) dB
p_House_Arp                  rms   -26.6 ( -3.7) dB  peak     0.5 ( -0.3)  crest    20.9 ( -0.4) dB  bar swing     5.6 ( +0.0) dB  last-first    -1.6 ( -0.1) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -25.2 ( -5.8) dB  peak     0.5 ( -0.5)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -21.5 ( +0.1) dB  peak     0.4 ( -0.0)  crest    13.6 ( -0.3) dB  bar swing     3.7 ( +1.6) dB  last-first    -0.4 ( -0.6) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -15.7 ( -1.2) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     4.4 ( -0.3) dB  last-first     3.8 ( +1.1) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.5 ( +0.0) dB  peak     1.4 ( +0.0)  crest    14.4 ( +0.1) dB  bar swing     2.9 ( -2.0) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.3 ( +1.9) dB  peak     0.3 ( +0.0)  crest    15.8 ( -1.3) dB  bar swing     6.4 ( +0.3) dB  last-first    -0.3 ( -0.3) dB
p_Punk_Arp                   rms   -16.9 ( +2.8) dB  peak     1.0 ( +0.2)  crest    17.2 ( -1.0) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.5 ( +0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.3 ( +0.6) dB  peak     0.5 ( -0.1)  crest    12.0 ( -2.3) dB  bar swing     1.2 ( -0.8) dB  last-first    -1.0 ( +0.9) dB
p_Punk_Lead                  rms   -16.8 ( +0.0) dB  peak     0.3 ( +0.0)  crest     7.6 ( +0.1) dB  bar swing     1.8 ( -0.2) dB  last-first    -0.2 ( -0.0) dB
p_Soul_Arp                   rms   -20.9 ( -3.6) dB  peak     0.6 ( -0.4)  crest    17.2 ( -0.1) dB  bar swing     2.8 ( -0.4) dB  last-first    -2.0 ( +0.5) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -18.0 ( -0.7) dB  peak     0.6 ( -0.4)  crest    13.4 ( -4.0) dB  bar swing     2.9 ( -0.8) dB  last-first     0.9 ( -0.6) dB
p_Soul_Lead                  rms   -24.5 ( +0.9) dB  peak     0.7 ( -0.0)  crest    20.9 ( -1.3) dB  bar swing     2.2 ( -0.1) dB  last-first     1.0 ( -0.1) dB
```

Performances (`/tmp/perfmeas`, per 8 bars):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 rep2r open rise swng turn  dbl
Ambient / Arp             10    2.7   100%  0.00 0.00    0%    0%    0.0    12%    83%   17%   0.0  0.0  0.0  0.0  1.4  604.7   1.5   1.6  0.0 0.32   40%   50%   68%    0%  -16% 1.00    0%  0.0
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%   57%    0%   -7% 1.00    0%  0.0
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   76.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%   58%    0%   -6% 1.00    0%  0.0
Ambient / Lead            10    1.5    88%  0.00 0.00    0%    0%    0.0    14%    90%    0%   1.3  0.0  0.4  0.8  0.4  412.1   4.0   4.0  1.0 0.61   12%   32%   57%    0%  +22% 1.00    0%  0.0
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.6   1.0   4.6  0.9 0.54   35%   19%   37%   50%   +4% 1.86    0%  4.4
Blues / Bass              20    7.7    83%  0.00 0.00    0%   98%    0.0    10%    53%   27%   0.0  0.0  0.0  0.0  0.0   39.8   0.0   2.1  0.0 0.29   56%    5%   43%    1%   -0% 1.86   93%  0.0
Blues / Chords            20   20.2    77%  3.20 0.00   10%   24%   35.7    18%    56%    0%   0.0  0.0  0.0  0.0  0.0   41.2   1.9   2.1  0.0 0.69   29%   24%   24%   41%   -0% 1.86   93%  4.4
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    13%    82%    3%   3.4  6.0  0.3  1.9  0.0   89.4   2.0   6.3  1.7 0.26   21%    5%    5%    1%  +27% 1.86    0%  0.0
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   20%   59%   -2% 1.00    0%  9.9
Country / Bass            15    4.2    92%  0.00 0.00    0%    0%    0.0     9%    74%   33%   0.0  0.0  0.0  1.2  0.0   17.9   0.0   2.7  0.0 0.47   80%   20%   75%    0%   +0% 1.00    0%  0.0
Country / Chords          15   22.5    82%  3.23 0.00    0%    0%   35.7    23%    56%   73%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.7  0.0 0.49   30%   80%   80%   36%   -1% 1.00    0%  0.0
Country / Lead            15    3.9    58%  0.00 0.00    0%   25%    0.0    21%    78%    0%   3.2  2.7  0.3  3.2  0.0  100.1   0.0   4.4  1.6 0.22   16%    0%    0%    0%  +39% 1.00    0%  3.1
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   68%   34%  +11% 1.00    0%  0.0
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%   86%    4%   -1% 1.00    0%  0.0
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    7.7    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%   55%    2%   -2% 1.00    0%  0.0
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   20%    0.0    15%    54%    0%   0.0  2.4  0.5  3.2  0.0   26.2  -2.0   5.6  0.8 0.77   20%    0%    0%   29%  +13% 1.00    9%  0.0
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%   86%    1%   +1% 1.00    0%  0.0
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%   71%    0%   +0% 1.00    0%  0.0
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    7.7    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%   57%    1%   +0% 1.00    0%  0.0
Heavy metal / Lead        22    7.5    82%  0.00 0.00    0%   51%    0.0    12%    53%    5%   0.0  0.0  0.0  2.7  0.0   27.2  -3.0   8.3  0.6 0.44   24%    0%    7%   78%   +7% 1.00    0%  0.0
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%    0%   50%   +2% 1.11    0%  0.0
House / Bass              18    8.0    83%  0.00 0.00    0%  100%    0.0     7%    50%  100%   0.0  0.0  0.0  0.0  0.0   26.3   0.0   3.2  0.0 0.59    4%  100%  100%    1%   +1% 1.11    0%  0.0
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    7.7     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   50%   56%   +2% 1.11    0%  0.0
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%   21%    0%  +25% 1.11    0%  0.0
Jazz / Arp                20    6.4   100%  0.00 0.00    0%    0%    0.0    13%    70%   19%   0.0  0.0  0.0  0.0  0.0  328.7   1.5   1.4  0.0 0.35   39%    1%    8%    2%   +5% 2.26    0% 10.1
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%  100%    4%   -1% 2.26    0%  0.0
Jazz / Chords             20    9.0    46%  3.00 0.00    0%    0%   35.7     8%    81%   10%   0.0  0.0  0.0  0.0  0.0    0.0  -3.1   7.2  1.6 0.41   27%   62%   69%   25%   -1% 2.26    0%  0.0
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%   20%    0%  +26% 2.26    0%  0.0
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   14%   47%   +2% 1.00    0%  2.7
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   54%   0.0  0.0  0.0  0.0  0.0   20.7   0.0   2.8  0.0 0.49   64%   62%  100%    0%   +0% 1.00    0%  0.0
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   50%   64%   +6% 1.00    0%  0.0
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    13%    83%    0%   2.5  1.2  0.0  2.2  0.0  125.9   0.0   4.7  1.8 0.17   25%    0%    0%    0%  +31% 1.00    0%  0.0
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%   55%    5%   +2% 1.00    0%  0.0
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%  100%    0%   +0% 1.00    0%  0.0
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.7     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%   65%    5%   +1% 1.00    0%  0.0
Punk / Lead               17    7.4    80%  0.00 0.00    0%   19%    0.0    13%    53%    0%   0.1  0.0  0.0  2.9  0.0   31.6  -5.0   6.6  0.8 0.63   15%    0%    0%   27%   +9% 1.00    0%  0.0
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%   60%    3%   -1% 1.42    0%  0.0
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  179.0   2.7   3.3  0.0 0.78   26%   17%   25%    1%   -5% 1.42    0%  1.6
Soul / Chords             18   16.5    82%  2.44 0.00   34%    0%    7.7    16%    40%    0%   0.0  0.0  0.0  2.9  0.0    0.0   3.0   3.3  0.0 0.50   45%    0%    0%   14%   +1% 1.42    0%  0.0
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.5  0.0   66.6   3.0   4.2  1.6 0.16   18%   10%   10%    0%  +22% 1.42    0%  0.0

ALL / Arp                170    7.4    89%  0.82 0.08    0%   48%    5.7    12%    59%   21%   0.0  0.0  0.0  0.0  0.1  238.1  -0.1   3.9  0.4 0.46   46%   26%   38%   25%   +2% 1.30    0%  2.8
ALL / Bass               175    6.9    87%  0.00 0.00    0%   58%    0.0    10%    57%   33%   0.0  0.0  0.1  0.1  0.1   40.6  -0.7   2.9  0.0 0.45   33%   39%   78%    1%   -1% 1.30   13%  0.2
ALL / Chords             175   16.9    73%  2.91 0.00   15%   29%   22.5    13%    56%   24%   0.0  0.0  0.0  0.3  0.0    4.7  -0.7   3.8  0.3 0.51   49%   52%   53%   24%   -0% 1.30   13%  0.5
ALL / Lead               170    4.5    67%  0.00 0.00    0%   13%    0.0    14%    72%    1%   1.7  1.4  0.2  2.6  0.0   82.3  -0.1   5.8  1.3 0.38   17%    8%   13%   16%  +21% 1.30    1%  0.3
```

Checkpoint 8: `checkpoints/Checkpoint 8 (cycle 40) - ambient brush, blues bends, acoustic levels.mp3` (+ timings, 4:00; before = cycle 34, after = cycle 39), ledger copy `checkpoints/ledger-cycle39.md`.

### Worst ten, rebuilt

1. (B) House Lead 6 dB quieter than at review 7 (-25.2 dB RMS): cycle 39 set Deep House Guitar by a held chord, but the lead plays it one note at a time.
2. (B) Soul chords never repeat a two-bar pattern (rep2 and rep2r 0 %): every bar's ghosts are rolled afresh; a comper repeats.
3. (A) Crunch Rhythm's halo in the sustain 3 to 6 dB under the overdriven recording (-14.5/-17.4 vs -11.5/-11.4 dB).
4. (A) The pick's attack in the model: Single Coil attack 9.6 and partials 9.7, steel presets 6 to 8 st dark at the attack. One try failed (cycle 37); what is left on the steel is pick noise, which the owner has asked to keep low.
5. (A) Metal Rhythm's sustain centroid +3.2 st over the distortion recording.
6. (B) Blues chords' chk 10 % and House chords sounding 28 %: no target set. Correction (cycle 43): House does have a target, chk 50 to 70 %, and sits in it at 52 %; Blues has none for chk, and 10 % is no fault by itself. Dropped.
7. (A) Banjo noise 9.8.
8. (A) Jazz Box Ballad and Jazz Hollow Body halo 10 dB under the jazz recording at .15 to .8 s.
9. (B) Country chords' identical bars 73 %, the highest of the strummed styles.
10. (A) Twelve String's even over odd partials +8.9 dB (no twelve-string recording to compare with, the reference is a six-string steel).

Track A: A1 to A6 and A8 built; A7 decided against. Every style has two cycles or more. Quiet reviews: none (the top three changed). CI: 13259c8's Mac job was cancelled on GitHub's side (Windows passed); 87e576a passed on both, which covers it.

Plan: 41 (B) House Lead's level and Soul's two-bar pattern, 42 (A) the Crunch amp's sustain, 43 (B) Blues and House muted hits, 44 (A) Metal Rhythm, 45 review 9.

## Review 9 (cycle 45, after 5d9e8bc)

Scores against the recordings not run again: no model changed since review 8 (Nylon 18.26, Steel 16.29, Single Coil 19.96, Jazz 16.31, Banjo 18.21). 10 of 210 presets at the ceiling, as at review 8. Performances: only Soul's chords changed (two-bar repeat 0 to 33 %, row 41).

The presets through their chains against the recordings (`ampcmp.py`); Crunch Rhythm, Metal Rhythm and Overdriven Single Coil moved:

```
Clean Single Coil      vs electric_guitar_clean centroid  +0.1  +1.1 st  halo real -22.3 -27.9 -29.3 preset -24.8 -28.9 -26.3  even/odd real  -0.6 preset  +0.9 dB
Compressed Country     vs electric_guitar_clean centroid  +1.2  +2.6 st  halo real -22.3 -27.9 -29.3 preset -22.4 -27.0 -27.5  even/odd real  -0.6 preset  +0.6 dB
British Crunch         vs overdriven_guitar   centroid  +2.2  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.1 -12.8 -14.3  even/odd real  -0.1 preset  +0.8 dB
Stacked Lead           vs distortion_guitar   centroid  +0.4  +0.7 st  halo real -12.2 -12.0 -14.5 preset -13.2 -13.7 -14.3  even/odd real  -2.0 preset  +0.8 dB
Jazz Hollow Body       vs electric_guitar_jazz centroid  -1.1  +0.2 st  halo real -19.9 -25.5 -29.6 preset -29.8 -34.8 -28.2  even/odd real  +1.1 preset  +1.4 dB
Twelve-String Chime    vs acoustic_guitar_steel centroid  -6.6  -1.7 st  halo real -21.6 -28.1 -31.8 preset -18.5 -22.1 -25.9  even/odd real  +4.5 preset  +7.9 dB
Fingerstyle Steel      vs acoustic_guitar_steel centroid  -7.7  -0.8 st  halo real -21.6 -28.1 -31.8 preset -24.2 -23.9 -22.0  even/odd real  +4.5 preset  +4.2 dB
Studio Nylon           vs acoustic_guitar_nylon centroid  -3.3  -0.0 st  halo real -28.4 -33.8 -31.1 preset -28.7 -31.9 -30.4  even/odd real  +5.0 preset  +3.0 dB
Steel Guitar           vs acoustic_guitar_steel centroid  -6.4  -0.5 st  halo real -21.6 -28.1 -31.8 preset -23.2 -23.1 -21.6  even/odd real  +4.5 preset  +4.3 dB
Nylon Guitar           vs acoustic_guitar_nylon centroid  -2.7  +0.3 st  halo real -28.4 -33.8 -31.1 preset -27.2 -29.8 -29.3  even/odd real  +5.0 preset  +3.4 dB
Twelve String          vs acoustic_guitar_steel centroid  -8.3  -2.7 st  halo real -21.6 -28.1 -31.8 preset -18.2 -22.0 -26.2  even/odd real  +4.5 preset  +8.9 dB
Single Coil Clean      vs electric_guitar_clean centroid  -0.6  +0.2 st  halo real -22.3 -27.9 -29.3 preset -25.7 -30.1 -27.2  even/odd real  -0.6 preset  +1.0 dB
Humbucker Clean        vs electric_guitar_clean centroid  -2.0  -0.6 st  halo real -22.3 -27.9 -29.3 preset -26.8 -32.5 -26.8  even/odd real  -0.6 preset  +1.3 dB
Jazz Box Ballad        vs electric_guitar_jazz centroid  -3.2  -1.9 st  halo real -19.9 -25.5 -29.6 preset -31.6 -36.7 -29.7  even/odd real  +1.1 preset  +1.8 dB
Overdriven Lead        vs overdriven_guitar   centroid  +2.1  -0.6 st  halo real -10.7 -11.5 -11.4 preset -11.5 -12.0 -12.5  even/odd real  -0.1 preset  +0.2 dB
Crunch Rhythm          vs overdriven_guitar   centroid  +2.0  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.4 -13.1 -14.2  even/odd real  -0.1 preset  +0.8 dB
Metal Rhythm           vs distortion_guitar   centroid  +1.6  +1.5 st  halo real -12.2 -12.0 -14.5 preset -12.1 -12.2 -13.7  even/odd real  -2.0 preset  +0.8 dB
Overdriven Single Coil vs distortion_guitar   centroid  +3.0  +2.8 st  halo real -12.2 -12.0 -14.5 preset -12.0 -13.2 -16.9  even/odd real  -2.0 preset  -0.7 dB
```

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -30.6 ( +0.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     0.9 ( -0.2)
c_Crunch_Rhythm              held   -17.6 ( +3.9) dB  ring    -0.5 (+22.7) dB  late    -4.2 (+28.3) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -32.9 ( -5.0) dB  ring   -20.0 ( +7.2) dB  late   -31.2 (+10.9) dB  peak     1.3 ( +0.1)
c_Steel_Guitar               held   -23.4 ( +5.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.2 ( +0.1)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    19.2 ( -1.7) ms  centroid  1105.6 (+331.1) Hz  halo   -36.1 ( +1.6)   -31.4 ( -3.4)   -15.3 ( -3.9) dB  late   -16.5 ( -3.8) dB  peak     0.2 ( -0.1)
n_Nylon_Guitar_6             attack    17.0 ( +1.5) ms  centroid  1234.8 (+380.9) Hz  halo   -34.3 ( +2.7)   -30.3 ( -1.4)   -15.0 ( -2.8) dB  late   -16.7 ( -3.8) dB  peak     0.4 ( -0.2)
n_Nylon_Guitar_9             attack    13.7 ( +1.2) ms  centroid  1365.2 (+431.0) Hz  halo   -31.9 ( +5.2)   -30.0 ( -0.2)   -15.7 ( -2.8) dB  late   -16.0 ( -3.1) dB  peak     0.6 ( -0.3)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2565.2 (+804.0) Hz  halo   -17.0 ( +7.0)   -21.4 ( +7.3)   -21.3 ( -6.0) dB  late     0.9 ( +6.4) dB  peak     0.4 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2719.9 (+711.2) Hz  halo   -16.3 ( +6.3)   -17.4 ( +6.3)   -23.0 ( -7.7) dB  late     1.3 ( +4.7) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2783.8 (+691.7) Hz  halo   -18.4 ( +7.1)   -19.5 ( +4.2)   -25.7 (-10.2) dB  late     1.4 ( +3.5) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1889.3 (+662.1) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.3 ( -0.0)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2162.0 (+559.8) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.5 ( -0.1)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2432.9 (+468.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.8 ( -0.1)
p_Ambient_Arp                rms   -22.9 ( -6.6) dB  peak     0.7 ( -0.5)  crest    19.9 ( +2.2) dB  bar swing    12.1 (+10.0) dB  last-first   -11.9 (-12.4) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    20.0 ( -2.4) dB  bar swing     6.9 ( -1.7) dB  last-first    -2.8 ( +0.3) dB
p_Ambient_Lead               rms   -23.8 ( +0.1) dB  peak     0.5 ( -0.1)  crest    17.5 ( -1.2) dB  bar swing     3.0 ( +1.2) dB  last-first    -0.6 ( -0.8) dB
p_Blues_Arp                  rms   -19.2 ( -4.1) dB  peak     0.8 ( -0.3)  crest    17.3 ( +1.3) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( -0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -17.6 ( -3.8) dB  peak     1.2 ( -0.3)  crest    19.1 ( +2.0) dB  bar swing     1.5 ( +0.5) dB  last-first    -1.5 ( -0.7) dB
p_Blues_Lead                 rms   -19.3 ( +4.2) dB  peak     0.4 ( +0.0)  crest    12.2 ( -3.3) dB  bar swing     4.2 ( +0.9) dB  last-first    -3.8 ( -1.0) dB
p_Country_Arp                rms   -22.0 ( -4.4) dB  peak     0.6 ( -0.4)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.7 ( +0.2) dB  last-first    -1.1 ( -0.0) dB
p_Country_Chords             rms   -18.3 ( -4.4) dB  peak     1.1 ( -0.3)  crest    18.7 ( +2.2) dB  bar swing     3.4 ( +1.9) dB  last-first    -3.4 ( -2.3) dB
p_Country_Lead               rms   -26.0 ( +1.0) dB  peak     0.7 ( +0.2)  crest    22.7 ( +2.2) dB  bar swing     6.3 ( +0.3) dB  last-first    -5.9 ( -0.7) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -17.8 ( +0.2) dB  peak     0.4 ( -0.1)  crest     9.7 ( -1.9) dB  bar swing     0.3 ( -3.3) dB  last-first    -0.1 ( -1.4) dB
p_Hard_rock_Lead             rms   -17.6 ( +3.3) dB  peak     0.4 ( +0.0)  crest     8.9 ( -3.1) dB  bar swing     1.4 ( -1.3) dB  last-first     0.9 ( -1.1) dB
p_Heavy_metal_Arp            rms   -17.0 ( -2.0) dB  peak     0.6 ( -0.3)  crest    12.8 ( -1.5) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -18.5 ( -2.7) dB  peak     0.4 ( -0.3)  crest    11.5 ( -1.7) dB  bar swing     0.1 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -18.6 ( +2.0) dB  peak     0.4 ( +0.0)  crest     9.8 ( -1.7) dB  bar swing     0.5 ( +0.1) dB  last-first     0.2 ( +0.0) dB
p_House_Arp                  rms   -26.6 ( -3.7) dB  peak     0.5 ( -0.3)  crest    20.9 ( -0.4) dB  bar swing     5.6 ( +0.0) dB  last-first    -1.6 ( -0.1) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -22.7 ( -3.3) dB  peak     0.6 ( -0.4)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -21.5 ( +0.1) dB  peak     0.4 ( -0.0)  crest    13.6 ( -0.3) dB  bar swing     3.7 ( +1.6) dB  last-first    -0.4 ( -0.6) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -15.7 ( -1.2) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     4.4 ( -0.3) dB  last-first     3.8 ( +1.1) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -11.5 ( +0.0) dB  peak     1.4 ( +0.0)  crest    14.4 ( +0.1) dB  bar swing     2.9 ( -2.0) dB  last-first     1.6 ( -1.5) dB
p_Pop_Lead                   rms   -25.3 ( +1.9) dB  peak     0.3 ( +0.0)  crest    15.8 ( -1.3) dB  bar swing     6.4 ( +0.3) dB  last-first    -0.3 ( -0.3) dB
p_Punk_Arp                   rms   -16.9 ( +2.8) dB  peak     1.0 ( +0.2)  crest    17.2 ( -1.0) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.5 ( +0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.3 ( +0.6) dB  peak     0.5 ( -0.1)  crest    12.0 ( -2.3) dB  bar swing     1.2 ( -0.8) dB  last-first    -1.0 ( +0.9) dB
p_Punk_Lead                  rms   -16.8 ( +0.0) dB  peak     0.3 ( +0.0)  crest     7.6 ( +0.1) dB  bar swing     1.8 ( -0.2) dB  last-first    -0.2 ( -0.0) dB
p_Soul_Arp                   rms   -20.9 ( -3.6) dB  peak     0.6 ( -0.4)  crest    17.2 ( -0.1) dB  bar swing     2.8 ( -0.4) dB  last-first    -2.0 ( +0.5) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -17.8 ( -0.5) dB  peak     0.6 ( -0.4)  crest    13.8 ( -3.7) dB  bar swing     3.1 ( -0.5) dB  last-first     0.8 ( -0.8) dB
p_Soul_Lead                  rms   -24.5 ( +0.9) dB  peak     0.7 ( -0.0)  crest    20.9 ( -1.3) dB  bar swing     2.2 ( -0.1) dB  last-first     1.0 ( -0.1) dB
```

Checkpoint 9: `checkpoints/Checkpoint 9 (cycle 45) - soul pattern, crunch sustain, metal rhythm.mp3` (+ timings, 3:15; before = cycle 39, after = cycle 44), ledger copy `checkpoints/ledger-cycle44.md`.

### Worst ten, rebuilt

1. (A) Overdriven Single Coil's sustain centroid +2.8 st over the distortion recording (target 1.5): cycle 42 raised its drive for the sustain and made it brighter, from +2.0.
2. (A) Compressed Country's sustain centroid +2.6 st over the clean recording.
3. (A) The pick's attack in the model: Single Coil attack 9.6 and partials 9.7, steel presets 6 to 8 st dark at the attack. One try failed (cycle 37).
4. (B) Country, Pop and Soul leads at -24 to -26 dB RMS on the probe, House's at -22.7, against chords at -11 to -18.
5. (A) The jazz guitars' halo 10 dB under the recording at .15 to .8 s: scanned in cycle 44, no knob closes it.
6. (B) Punk chords' velocity spread and Heavy metal's identical bars sit near the edge of their targets.
7. (A) Twelve String's sustain centroid -2.7 st and even over odd +8.9 dB (against a six-string recording).
8. (A) Banjo noise 9.8.
9. (B) Country chords' identical bars, the highest of the strummed styles.
10. (A) 10 of 210 presets at the ceiling at full velocity.

Quiet reviews: none (the top three changed). CI: 879668c and 0bd6bb7 passed on Windows and Mac.

Plan: 46 (A) Overdriven Single Coil and Compressed Country, 47 (B) the leads' levels, 48 (A) the single coil's attack, 49 (B) Country chords, 50 review 10.

## Review 10 (cycle 50, written after cycle 51, 285c08f)

Scores against the recordings: Nylon 16.73 (18.26 at review 9), Single Coil 18.18 (19.96), Steel 16.29, Jazz 16.31, Banjo 18.21. The first two models to move since review 5, both by giving each string its own brightness.

CPU, three alternating runs against 80c3811: Nylon 12.5 9.5 9.1 before, 10.4 9.1 8.9 now; Single Coil 11.5 10.8 11.1 before, 8.4 10.8 12.0 now. 10 of 210 presets at the ceiling.

The presets through their chains against the recordings (`ampcmp.py`):

```
Clean Single Coil      vs electric_guitar_clean centroid  -1.0  -0.1 st  halo real -22.3 -27.9 -29.3 preset -26.4 -30.5 -28.1  even/odd real  -0.6 preset  +0.9 dB
Compressed Country     vs electric_guitar_clean centroid  +0.1  +0.7 st  halo real -22.3 -27.9 -29.3 preset -23.5 -28.2 -28.6  even/odd real  -0.6 preset  +1.0 dB
British Crunch         vs overdriven_guitar   centroid  +2.2  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.1 -12.8 -14.3  even/odd real  -0.1 preset  +0.8 dB
Stacked Lead           vs distortion_guitar   centroid  +0.4  +0.7 st  halo real -12.2 -12.0 -14.5 preset -13.2 -13.7 -14.3  even/odd real  -2.0 preset  +0.8 dB
Jazz Hollow Body       vs electric_guitar_jazz centroid  -1.1  +0.2 st  halo real -19.9 -25.5 -29.6 preset -29.8 -34.8 -28.2  even/odd real  +1.1 preset  +1.4 dB
Twelve-String Chime    vs acoustic_guitar_steel centroid  -6.6  -1.7 st  halo real -21.6 -28.1 -31.8 preset -18.5 -22.1 -25.9  even/odd real  +4.5 preset  +7.9 dB
Fingerstyle Steel      vs acoustic_guitar_steel centroid  -7.7  -0.8 st  halo real -21.6 -28.1 -31.8 preset -24.2 -23.9 -22.0  even/odd real  +4.5 preset  +4.2 dB
Studio Nylon           vs acoustic_guitar_nylon centroid  -1.0  +1.2 st  halo real -28.4 -33.8 -31.1 preset -27.2 -30.6 -29.6  even/odd real  +5.0 preset  +2.8 dB
Steel Guitar           vs acoustic_guitar_steel centroid  -6.8  -0.4 st  halo real -21.6 -28.1 -31.8 preset -23.1 -23.1 -21.6  even/odd real  +4.5 preset  +4.4 dB
Nylon Guitar           vs acoustic_guitar_nylon centroid  -0.7  +1.4 st  halo real -28.4 -33.8 -31.1 preset -25.8 -28.4 -28.4  even/odd real  +5.0 preset  +3.2 dB
Twelve String          vs acoustic_guitar_steel centroid  -8.3  -2.7 st  halo real -21.6 -28.1 -31.8 preset -18.2 -22.0 -26.2  even/odd real  +4.5 preset  +8.9 dB
Single Coil Clean      vs electric_guitar_clean centroid  -1.7  -1.1 st  halo real -22.3 -27.9 -29.3 preset -27.4 -31.7 -29.0  even/odd real  -0.6 preset  +1.0 dB
Humbucker Clean        vs electric_guitar_clean centroid  -2.0  -0.6 st  halo real -22.3 -27.9 -29.3 preset -26.8 -32.5 -26.8  even/odd real  -0.6 preset  +1.3 dB
Jazz Box Ballad        vs electric_guitar_jazz centroid  -3.2  -1.9 st  halo real -19.9 -25.5 -29.6 preset -31.6 -36.7 -29.7  even/odd real  +1.1 preset  +1.8 dB
Overdriven Lead        vs overdriven_guitar   centroid  +2.1  -0.6 st  halo real -10.7 -11.5 -11.4 preset -11.5 -12.0 -12.5  even/odd real  -0.1 preset  +0.2 dB
Crunch Rhythm          vs overdriven_guitar   centroid  +2.0  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.4 -13.1 -14.2  even/odd real  -0.1 preset  +0.8 dB
Metal Rhythm           vs distortion_guitar   centroid  +1.6  +1.5 st  halo real -12.2 -12.0 -14.5 preset -12.1 -12.2 -13.7  even/odd real  -2.0 preset  +0.8 dB
Overdriven Single Coil vs distortion_guitar   centroid  +0.7  +0.9 st  halo real -12.2 -12.0 -14.5 preset -13.9 -14.9 -18.1  even/odd real  -2.0 preset  -1.0 dB
```

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -30.6 ( +0.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     0.9 ( -0.2)
c_Crunch_Rhythm              held   -17.6 ( +3.9) dB  ring    -0.5 (+22.7) dB  late    -4.2 (+28.3) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -33.2 ( -5.3) dB  ring   -20.6 ( +6.7) dB  late   -31.5 (+10.6) dB  peak     1.3 ( +0.0)
c_Steel_Guitar               held   -25.4 ( +3.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.1 ( -0.0)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    19.2 ( -1.7) ms  centroid  1345.4 (+570.9) Hz  halo   -31.6 ( +6.2)   -29.9 ( -1.9)   -15.6 ( -4.3) dB  late   -16.1 ( -3.4) dB  peak     0.2 ( -0.1)
n_Nylon_Guitar_6             attack    19.0 ( +3.6) ms  centroid  1519.8 (+665.8) Hz  halo   -29.4 ( +7.6)   -28.6 ( +0.3)   -15.5 ( -3.3) dB  late   -16.4 ( -3.4) dB  peak     0.4 ( -0.2)
n_Nylon_Guitar_9             attack    13.7 ( +1.2) ms  centroid  1694.4 (+760.2) Hz  halo   -27.3 ( +9.8)   -27.4 ( +2.5)   -15.7 ( -2.8) dB  late   -16.0 ( -3.1) dB  peak     0.6 ( -0.3)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2565.2 (+804.0) Hz  halo   -17.0 ( +7.0)   -21.4 ( +7.3)   -21.3 ( -6.0) dB  late     0.9 ( +6.4) dB  peak     0.4 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2719.9 (+711.2) Hz  halo   -16.3 ( +6.3)   -17.4 ( +6.3)   -23.0 ( -7.7) dB  late     1.3 ( +4.7) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2783.8 (+691.7) Hz  halo   -18.4 ( +7.1)   -19.5 ( +4.2)   -25.7 (-10.2) dB  late     1.4 ( +3.5) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1895.4 (+668.2) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.2 ( -0.1)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2164.5 (+562.4) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.4 ( -0.2)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2433.9 (+469.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.6 ( -0.3)
p_Ambient_Arp                rms   -22.9 ( -6.6) dB  peak     0.7 ( -0.5)  crest    19.9 ( +2.2) dB  bar swing    12.1 (+10.0) dB  last-first   -11.9 (-12.4) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    20.0 ( -2.4) dB  bar swing     6.9 ( -1.7) dB  last-first    -2.8 ( +0.3) dB
p_Ambient_Lead               rms   -23.9 ( +0.1) dB  peak     0.5 ( -0.1)  crest    17.6 ( -1.0) dB  bar swing     3.0 ( +1.2) dB  last-first    -0.6 ( -0.8) dB
p_Blues_Arp                  rms   -19.2 ( -4.1) dB  peak     0.8 ( -0.3)  crest    17.3 ( +1.3) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( -0.0) dB
p_Blues_Bass                 rms   -18.0 ( +0.1) dB  peak     0.5 ( -0.0)  crest    11.4 ( -0.2) dB  bar swing     0.7 ( -0.0) dB  last-first    -0.4 ( +0.0) dB
p_Blues_Chords               rms   -17.6 ( -3.8) dB  peak     1.2 ( -0.3)  crest    19.1 ( +2.0) dB  bar swing     1.5 ( +0.5) dB  last-first    -1.5 ( -0.7) dB
p_Blues_Lead                 rms   -19.3 ( +4.2) dB  peak     0.4 ( +0.0)  crest    12.2 ( -3.3) dB  bar swing     4.2 ( +0.9) dB  last-first    -3.7 ( -0.9) dB
p_Country_Arp                rms   -22.0 ( -4.4) dB  peak     0.6 ( -0.4)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.7 ( +0.2) dB  last-first    -1.1 ( -0.0) dB
p_Country_Chords             rms   -18.0 ( -4.1) dB  peak     1.2 ( -0.2)  crest    19.5 ( +3.0) dB  bar swing     3.3 ( +1.8) dB  last-first    -3.2 ( -2.2) dB
p_Country_Lead               rms   -26.0 ( +1.0) dB  peak     0.7 ( +0.2)  crest    22.8 ( +2.3) dB  bar swing     6.3 ( +0.2) dB  last-first    -5.8 ( -0.6) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -17.8 ( +0.2) dB  peak     0.4 ( -0.1)  crest     9.7 ( -1.9) dB  bar swing     0.3 ( -3.3) dB  last-first    -0.1 ( -1.4) dB
p_Hard_rock_Lead             rms   -16.9 ( +4.0) dB  peak     0.3 ( -0.0)  crest     7.8 ( -4.2) dB  bar swing     1.4 ( -1.3) dB  last-first     1.0 ( -1.0) dB
p_Heavy_metal_Arp            rms   -17.0 ( -2.0) dB  peak     0.6 ( -0.3)  crest    12.8 ( -1.5) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -18.5 ( -2.7) dB  peak     0.4 ( -0.3)  crest    11.5 ( -1.7) dB  bar swing     0.1 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -18.6 ( +2.0) dB  peak     0.4 ( +0.0)  crest     9.8 ( -1.7) dB  bar swing     0.5 ( +0.1) dB  last-first     0.2 ( +0.0) dB
p_House_Arp                  rms   -26.6 ( -3.6) dB  peak     0.5 ( -0.3)  crest    20.8 ( -0.5) dB  bar swing     5.7 ( +0.1) dB  last-first    -1.7 ( -0.2) dB
p_House_Bass                 rms   -17.5 ( +0.1) dB  peak     0.5 ( +0.0)  crest    11.3 ( +0.1) dB  bar swing     1.3 ( -0.0) dB  last-first    -0.6 ( +0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -22.8 ( -3.3) dB  peak     0.6 ( -0.4)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -21.5 ( +0.1) dB  peak     0.4 ( -0.0)  crest    13.6 ( -0.3) dB  bar swing     3.7 ( +1.6) dB  last-first    -0.4 ( -0.6) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -15.7 ( -1.2) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     4.4 ( -0.3) dB  last-first     3.8 ( +1.1) dB
p_Pop_Bass                   rms   -18.3 ( +0.0) dB  peak     0.6 ( +0.0)  crest    14.1 ( +0.0) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.2 ( +0.1) dB
p_Pop_Chords                 rms   -13.1 ( -1.6) dB  peak     1.3 ( -0.1)  crest    15.4 ( +1.0) dB  bar swing     3.1 ( -1.8) dB  last-first     2.0 ( -1.2) dB
p_Pop_Lead                   rms   -23.7 ( +3.4) dB  peak     0.4 ( +0.1)  crest    15.9 ( -1.3) dB  bar swing     6.4 ( +0.3) dB  last-first    -0.3 ( -0.3) dB
p_Punk_Arp                   rms   -16.5 ( +3.2) dB  peak     1.0 ( +0.2)  crest    16.5 ( -1.7) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.9 ( -0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.3 ( +0.6) dB  peak     0.5 ( -0.1)  crest    12.0 ( -2.3) dB  bar swing     1.2 ( -0.8) dB  last-first    -1.0 ( +0.9) dB
p_Punk_Lead                  rms   -16.6 ( +0.2) dB  peak     0.4 ( +0.0)  crest     7.5 ( -0.1) dB  bar swing     2.0 ( -0.1) dB  last-first    -0.1 ( +0.1) dB
p_Soul_Arp                   rms   -21.0 ( -3.7) dB  peak     0.7 ( -0.3)  crest    17.2 ( -0.1) dB  bar swing     2.8 ( -0.4) dB  last-first    -2.0 ( +0.5) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -17.8 ( -0.5) dB  peak     0.6 ( -0.4)  crest    13.8 ( -3.7) dB  bar swing     3.1 ( -0.5) dB  last-first     0.8 ( -0.8) dB
p_Soul_Lead                  rms   -24.5 ( +0.8) dB  peak     0.7 ( -0.0)  crest    21.0 ( -1.2) dB  bar swing     2.2 ( -0.2) dB  last-first     1.0 ( -0.2) dB
```

Checkpoint 10: `checkpoints/Checkpoint 10 (cycle 51) - string brightness, country strums.mp3` (+ timings, 3:21; before = cycle 44, after = cycle 51), ledger copy `checkpoints/ledger-cycle51.md`.

### Worst ten, rebuilt

1. (A) Steel presets 6 to 8 st dark at the attack (Steel Guitar -6.8): the recorded steel has a bright pick scrape, a question for the owner's ear. One try failed (cycle 37).
2. (A) Single Coil's attack 9.6 and partials 9.5: brightness is solved, the comb's nulls are not.
3. (B) The Country, Soul and Ambient leads at -24 to -26 dB RMS on the probe.
4. (A) Nylon Guitar's sustain centroid +1.4 st, from +0.3 before cycle 51.
5. (A) The jazz guitars' halo (cycle 44: no knob closes it).
6. (A) Twelve String's sustain -2.7 st (against a six-string recording).
7. (A) Banjo noise 9.8 and brightness 8.3, the latter mostly notes below and above the instrument's range.
8. (B) House and Pop basses' identical bars.
9. (B) Punk chords' velocity spread at the edge of its target.
10. (A) 10 of 210 presets at the ceiling at full velocity.

Quiet reviews: none (the top three changed).

Plan: 52 (A) the nylon's sustain, 53 (B) the basses' bars, 54 (A) the single coil's comb, 55 review 11.

## Review 11 (cycle 55, after 19785bb)

Scores against the recordings: Nylon 16.73, Steel 16.29, Jazz 16.31, Banjo 18.21, Single Coil 15.35 at Pickup .8 where the recording sits (18.18 at the default .5, the number used until now; the two are not comparable with each other). No model changed since review 10. 10 of 210 presets at the ceiling.

The presets through their chains against the recordings (`ampcmp.py`); the three clean single coils moved:

```
Clean Single Coil      vs electric_guitar_clean centroid  -0.8  +0.3 st  halo real -22.3 -27.9 -29.3 preset -27.0 -30.3 -29.5  even/odd real  -0.6 preset  +0.8 dB
Compressed Country     vs electric_guitar_clean centroid  +0.5  +1.6 st  halo real -22.3 -27.9 -29.3 preset -23.4 -28.7 -28.8  even/odd real  -0.6 preset  +0.6 dB
British Crunch         vs overdriven_guitar   centroid  +2.2  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.1 -12.8 -14.3  even/odd real  -0.1 preset  +0.8 dB
Stacked Lead           vs distortion_guitar   centroid  +0.4  +0.7 st  halo real -12.2 -12.0 -14.5 preset -13.2 -13.7 -14.3  even/odd real  -2.0 preset  +0.8 dB
Jazz Hollow Body       vs electric_guitar_jazz centroid  -1.1  +0.2 st  halo real -19.9 -25.5 -29.6 preset -29.8 -34.8 -28.2  even/odd real  +1.1 preset  +1.4 dB
Twelve-String Chime    vs acoustic_guitar_steel centroid  -6.6  -1.7 st  halo real -21.6 -28.1 -31.8 preset -18.5 -22.1 -25.9  even/odd real  +4.5 preset  +7.9 dB
Fingerstyle Steel      vs acoustic_guitar_steel centroid  -7.7  -0.8 st  halo real -21.6 -28.1 -31.8 preset -24.2 -23.9 -22.0  even/odd real  +4.5 preset  +4.2 dB
Studio Nylon           vs acoustic_guitar_nylon centroid  -1.0  +1.2 st  halo real -28.4 -33.8 -31.1 preset -27.2 -30.6 -29.6  even/odd real  +5.0 preset  +2.8 dB
Steel Guitar           vs acoustic_guitar_steel centroid  -6.8  -0.4 st  halo real -21.6 -28.1 -31.8 preset -23.1 -23.1 -21.6  even/odd real  +4.5 preset  +4.4 dB
Nylon Guitar           vs acoustic_guitar_nylon centroid  -0.7  +1.4 st  halo real -28.4 -33.8 -31.1 preset -25.8 -28.4 -28.4  even/odd real  +5.0 preset  +3.2 dB
Twelve String          vs acoustic_guitar_steel centroid  -8.3  -2.7 st  halo real -21.6 -28.1 -31.8 preset -18.2 -22.0 -26.2  even/odd real  +4.5 preset  +8.9 dB
Single Coil Clean      vs electric_guitar_clean centroid  -0.5  +0.5 st  halo real -22.3 -27.9 -29.3 preset -26.0 -30.3 -27.9  even/odd real  -0.6 preset  +0.5 dB
Humbucker Clean        vs electric_guitar_clean centroid  -2.0  -0.6 st  halo real -22.3 -27.9 -29.3 preset -26.8 -32.5 -26.8  even/odd real  -0.6 preset  +1.3 dB
Jazz Box Ballad        vs electric_guitar_jazz centroid  -3.2  -1.9 st  halo real -19.9 -25.5 -29.6 preset -31.6 -36.7 -29.7  even/odd real  +1.1 preset  +1.8 dB
Overdriven Lead        vs overdriven_guitar   centroid  +2.1  -0.6 st  halo real -10.7 -11.5 -11.4 preset -11.5 -12.0 -12.5  even/odd real  -0.1 preset  +0.2 dB
Crunch Rhythm          vs overdriven_guitar   centroid  +2.0  -0.7 st  halo real -10.7 -11.5 -11.4 preset -12.4 -13.1 -14.2  even/odd real  -0.1 preset  +0.8 dB
Metal Rhythm           vs distortion_guitar   centroid  +1.6  +1.5 st  halo real -12.2 -12.0 -14.5 preset -12.1 -12.2 -13.7  even/odd real  -2.0 preset  +0.8 dB
Overdriven Single Coil vs distortion_guitar   centroid  +0.7  +0.9 st  halo real -12.2 -12.0 -14.5 preset -13.9 -14.9 -18.1  even/odd real  -2.0 preset  -1.0 dB
```

Probe against the baseline (1.12.0):

```
c_Campfire_Strum             held   -30.6 ( +0.2) dB  ring   -15.7 ( +4.3) dB  late   -21.5 ( +8.0) dB  peak     0.9 ( -0.2)
c_Crunch_Rhythm              held   -17.6 ( +3.9) dB  ring    -0.5 (+22.7) dB  late    -4.2 (+28.3) dB  peak     0.4 ( -0.1)
c_Humbucker_Clean            held   -21.0 ( +1.9) dB  ring   -22.0 ( +1.7) dB  late   -31.4 ( +1.8) dB  peak     0.6 ( -0.3)
c_Jazz_Box_Ballad            held   -17.2 ( +2.1) dB  ring   -14.9 ( +2.6) dB  late   -21.4 ( +2.9) dB  peak     0.6 ( -0.2)
c_Nylon_Guitar               held   -33.2 ( -5.3) dB  ring   -20.6 ( +6.7) dB  late   -31.5 (+10.6) dB  peak     1.3 ( +0.0)
c_Steel_Guitar               held   -25.4 ( +3.9) dB  ring   -16.4 ( +4.5) dB  late   -22.0 ( +8.3) dB  peak     1.1 ( -0.0)
n_Humbucker_Clean_3          attack     6.7 ( -0.0) ms  centroid  1434.7 (+166.6) Hz  halo   -44.4 ( +1.7)   -32.5 ( -0.1)   -15.6 ( -0.1) dB  late    -8.8 ( +0.5) dB  peak     0.2 ( +0.0)
n_Humbucker_Clean_6          attack     3.5 ( -3.1) ms  centroid  1582.5 (+133.0) Hz  halo   -40.7 ( +5.2)   -32.1 ( +0.3)   -15.6 ( -0.1) dB  late    -8.1 ( +1.2) dB  peak     0.3 ( -0.0)
n_Humbucker_Clean_9          attack     3.4 ( -3.1) ms  centroid  1703.5 (+129.0) Hz  halo   -35.4 (+10.5)   -31.7 ( +0.4)   -15.5 ( -0.2) dB  late    -7.4 ( +2.3) dB  peak     0.4 ( -0.1)
n_Nylon_Guitar_3             attack    19.2 ( -1.7) ms  centroid  1345.4 (+570.9) Hz  halo   -31.6 ( +6.2)   -29.9 ( -1.9)   -15.6 ( -4.3) dB  late   -16.1 ( -3.4) dB  peak     0.2 ( -0.1)
n_Nylon_Guitar_6             attack    19.0 ( +3.6) ms  centroid  1519.8 (+665.8) Hz  halo   -29.4 ( +7.6)   -28.6 ( +0.3)   -15.5 ( -3.3) dB  late   -16.4 ( -3.4) dB  peak     0.4 ( -0.2)
n_Nylon_Guitar_9             attack    13.7 ( +1.2) ms  centroid  1694.4 (+760.2) Hz  halo   -27.3 ( +9.8)   -27.4 ( +2.5)   -15.7 ( -2.8) dB  late   -16.0 ( -3.1) dB  peak     0.6 ( -0.3)
n_Overdriven_Lead_3          attack     2.6 ( -3.6) ms  centroid  2565.2 (+804.0) Hz  halo   -17.0 ( +7.0)   -21.4 ( +7.3)   -21.3 ( -6.0) dB  late     0.9 ( +6.4) dB  peak     0.4 ( +0.1)
n_Overdriven_Lead_6          attack     2.5 ( -2.4) ms  centroid  2719.9 (+711.2) Hz  halo   -16.3 ( +6.3)   -17.4 ( +6.3)   -23.0 ( -7.7) dB  late     1.3 ( +4.7) dB  peak     0.3 ( +0.0)
n_Overdriven_Lead_9          attack     1.6 ( -3.2) ms  centroid  2783.8 (+691.7) Hz  halo   -18.4 ( +7.1)   -19.5 ( +4.2)   -25.7 (-10.2) dB  late     1.4 ( +3.5) dB  peak     0.3 ( +0.0)
n_Steel_Guitar_3             attack    10.8 ( -0.0) ms  centroid  1895.4 (+668.2) Hz  halo   -31.3 ( -1.8)   -29.2 ( +0.1)   -18.6 ( -2.2) dB  late   -13.9 ( +1.7) dB  peak     0.2 ( -0.1)
n_Steel_Guitar_6             attack    10.7 ( -0.0) ms  centroid  2164.5 (+562.4) Hz  halo   -31.0 ( -0.4)   -28.8 ( +1.0)   -18.1 ( -1.1) dB  late   -14.1 ( +1.6) dB  peak     0.4 ( -0.2)
n_Steel_Guitar_9             attack     4.5 ( -6.1) ms  centroid  2433.9 (+469.9) Hz  halo   -30.6 ( -0.2)   -28.5 ( +1.2)   -17.6 ( -0.8) dB  late   -14.2 ( +1.6) dB  peak     0.6 ( -0.3)
p_Ambient_Arp                rms   -22.9 ( -6.6) dB  peak     0.7 ( -0.5)  crest    19.9 ( +2.2) dB  bar swing    12.1 (+10.0) dB  last-first   -11.9 (-12.4) dB
p_Ambient_Bass               rms   -27.7 ( +0.1) dB  peak     0.3 ( +0.0)  crest    18.4 ( -0.0) dB  bar swing    21.0 ( +0.1) dB  last-first   -20.9 ( -0.1) dB
p_Ambient_Chords             rms   -27.1 ( +0.9) dB  peak     0.4 ( -0.1)  crest    20.0 ( -2.4) dB  bar swing     6.9 ( -1.7) dB  last-first    -2.8 ( +0.3) dB
p_Ambient_Lead               rms   -23.9 ( +0.1) dB  peak     0.5 ( -0.1)  crest    17.6 ( -1.0) dB  bar swing     3.0 ( +1.2) dB  last-first    -0.6 ( -0.8) dB
p_Blues_Arp                  rms   -19.2 ( -4.1) dB  peak     0.8 ( -0.3)  crest    17.3 ( +1.3) dB  bar swing     0.6 ( -0.1) dB  last-first     0.1 ( -0.0) dB
p_Blues_Bass                 rms   -18.1 ( -0.1) dB  peak     0.5 ( +0.0)  crest    12.3 ( +0.6) dB  bar swing     0.5 ( -0.1) dB  last-first    -0.3 ( +0.1) dB
p_Blues_Chords               rms   -17.6 ( -3.8) dB  peak     1.2 ( -0.3)  crest    19.1 ( +2.0) dB  bar swing     1.5 ( +0.5) dB  last-first    -1.5 ( -0.7) dB
p_Blues_Lead                 rms   -19.3 ( +4.2) dB  peak     0.4 ( +0.0)  crest    12.2 ( -3.3) dB  bar swing     4.2 ( +0.9) dB  last-first    -3.7 ( -0.9) dB
p_Country_Arp                rms   -22.0 ( -4.4) dB  peak     0.6 ( -0.4)  crest    17.8 ( -0.0) dB  bar swing     4.6 ( -0.1) dB  last-first    -4.0 ( -0.0) dB
p_Country_Bass               rms   -16.4 ( -0.1) dB  peak     0.7 ( +0.0)  crest    13.2 ( +0.7) dB  bar swing     2.7 ( +0.2) dB  last-first    -1.1 ( -0.0) dB
p_Country_Chords             rms   -18.0 ( -4.1) dB  peak     1.2 ( -0.2)  crest    19.5 ( +3.0) dB  bar swing     3.3 ( +1.8) dB  last-first    -3.2 ( -2.2) dB
p_Country_Lead               rms   -26.0 ( +1.0) dB  peak     0.7 ( +0.2)  crest    22.8 ( +2.3) dB  bar swing     6.3 ( +0.2) dB  last-first    -5.8 ( -0.6) dB
p_Hard_rock_Arp              rms   -21.6 ( +0.4) dB  peak     0.5 ( -0.3)  crest    16.4 ( -4.1) dB  bar swing     7.4 ( -1.5) dB  last-first     5.0 ( -2.1) dB
p_Hard_rock_Bass             rms   -19.3 ( +0.0) dB  peak     0.8 ( +0.0)  crest    17.7 ( +0.0) dB  bar swing     2.8 ( +0.0) dB  last-first    -0.8 ( -0.2) dB
p_Hard_rock_Chords           rms   -17.8 ( +0.2) dB  peak     0.4 ( -0.1)  crest     9.7 ( -1.9) dB  bar swing     0.3 ( -3.3) dB  last-first    -0.1 ( -1.4) dB
p_Hard_rock_Lead             rms   -16.9 ( +4.0) dB  peak     0.3 ( -0.0)  crest     7.8 ( -4.2) dB  bar swing     1.4 ( -1.3) dB  last-first     1.0 ( -1.0) dB
p_Heavy_metal_Arp            rms   -17.0 ( -2.0) dB  peak     0.6 ( -0.3)  crest    12.8 ( -1.5) dB  bar swing     0.3 ( +0.1) dB  last-first    -0.2 ( -0.1) dB
p_Heavy_metal_Bass           rms   -16.7 ( -0.0) dB  peak     0.7 ( +0.1)  crest    14.0 ( +1.3) dB  bar swing     0.2 ( -0.1) dB  last-first    -0.0 ( -0.0) dB
p_Heavy_metal_Chords         rms   -18.5 ( -2.7) dB  peak     0.4 ( -0.3)  crest    11.5 ( -1.7) dB  bar swing     0.1 ( -0.0) dB  last-first    -0.1 ( -0.2) dB
p_Heavy_metal_Lead           rms   -18.6 ( +2.0) dB  peak     0.4 ( +0.0)  crest     9.8 ( -1.7) dB  bar swing     0.5 ( +0.1) dB  last-first     0.2 ( +0.0) dB
p_House_Arp                  rms   -26.6 ( -3.6) dB  peak     0.5 ( -0.3)  crest    20.8 ( -0.5) dB  bar swing     5.7 ( +0.1) dB  last-first    -1.7 ( -0.2) dB
p_House_Bass                 rms   -17.7 ( -0.1) dB  peak     0.5 ( +0.0)  crest    11.4 ( +0.3) dB  bar swing     1.2 ( -0.1) dB  last-first    -0.7 ( -0.1) dB
p_House_Chords               rms   -21.3 ( -1.2) dB  peak     1.2 ( -0.3)  crest    23.0 ( -0.5) dB  bar swing     0.8 ( -1.1) dB  last-first     0.8 ( -0.4) dB
p_House_Lead                 rms   -22.8 ( -3.3) dB  peak     0.6 ( -0.4)  crest    18.6 ( -0.9) dB  bar swing     5.6 ( -0.1) dB  last-first    -2.3 ( +0.4) dB
p_Jazz_Arp                   rms   -21.5 ( +0.1) dB  peak     0.4 ( -0.0)  crest    13.6 ( -0.3) dB  bar swing     3.7 ( +1.6) dB  last-first    -0.4 ( -0.6) dB
p_Jazz_Bass                  rms   -18.6 ( +0.1) dB  peak     0.5 ( +0.0)  crest    13.3 ( +0.1) dB  bar swing     1.8 ( -0.0) dB  last-first    -1.8 ( +0.0) dB
p_Jazz_Chords                rms   -19.3 ( -0.2) dB  peak     0.6 ( -0.2)  crest    15.5 ( -2.3) dB  bar swing     3.7 ( +2.3) dB  last-first    -3.7 ( -2.3) dB
p_Jazz_Lead                  rms   -21.4 ( +0.1) dB  peak     0.6 ( -0.1)  crest    16.5 ( -1.6) dB  bar swing     7.0 ( -0.1) dB  last-first    -4.7 ( +0.0) dB
p_Pop_Arp                    rms   -15.7 ( -1.2) dB  peak     0.8 ( -0.2)  crest    14.2 ( -0.4) dB  bar swing     4.4 ( -0.3) dB  last-first     3.8 ( +1.1) dB
p_Pop_Bass                   rms   -18.4 ( -0.1) dB  peak     0.6 ( +0.0)  crest    14.3 ( +0.1) dB  bar swing     2.4 ( +0.6) dB  last-first    -1.8 ( -0.5) dB
p_Pop_Chords                 rms   -13.1 ( -1.6) dB  peak     1.3 ( -0.1)  crest    15.4 ( +1.0) dB  bar swing     3.1 ( -1.8) dB  last-first     2.0 ( -1.2) dB
p_Pop_Lead                   rms   -23.7 ( +3.4) dB  peak     0.4 ( +0.1)  crest    15.9 ( -1.3) dB  bar swing     6.4 ( +0.3) dB  last-first    -0.3 ( -0.3) dB
p_Punk_Arp                   rms   -16.5 ( +3.2) dB  peak     1.0 ( +0.2)  crest    16.5 ( -1.7) dB  bar swing     2.6 ( -0.1) dB  last-first    -1.9 ( -0.2) dB
p_Punk_Bass                  rms   -17.4 ( +0.3) dB  peak     0.9 ( -0.0)  crest    16.8 ( -0.4) dB  bar swing     1.6 ( -0.4) dB  last-first    -0.5 ( -0.1) dB
p_Punk_Chords                rms   -18.3 ( +0.6) dB  peak     0.5 ( -0.1)  crest    12.0 ( -2.3) dB  bar swing     1.2 ( -0.8) dB  last-first    -1.0 ( +0.9) dB
p_Punk_Lead                  rms   -16.6 ( +0.2) dB  peak     0.4 ( +0.0)  crest     7.5 ( -0.1) dB  bar swing     2.0 ( -0.1) dB  last-first    -0.1 ( +0.1) dB
p_Soul_Arp                   rms   -21.0 ( -3.7) dB  peak     0.7 ( -0.3)  crest    17.2 ( -0.1) dB  bar swing     2.8 ( -0.4) dB  last-first    -2.0 ( +0.5) dB
p_Soul_Bass                  rms   -16.7 ( +0.1) dB  peak     0.8 ( +0.0)  crest    14.9 ( +0.2) dB  bar swing     2.7 ( -0.0) dB  last-first    -0.2 ( -0.1) dB
p_Soul_Chords                rms   -17.8 ( -0.5) dB  peak     0.6 ( -0.4)  crest    13.8 ( -3.7) dB  bar swing     3.1 ( -0.5) dB  last-first     0.8 ( -0.8) dB
p_Soul_Lead                  rms   -24.5 ( +0.8) dB  peak     0.7 ( -0.0)  crest    21.0 ( -1.2) dB  bar swing     2.2 ( -0.2) dB  last-first     1.0 ( -0.2) dB
```

Performances (`/tmp/perfmeas`, per 8 bars; Country chords and four basses changed since review 8):

```
style / role               n  n/bar sound   s/hit full  chk  palm   stag  vel%   mt16 same    vib bend slid  ham harm  endSD  push  phr8 rest clmx  alt rep2 rep2r open rise swng turn  dbl
Ambient / Arp             10    2.7   100%  0.00 0.00    0%    0%    0.0    12%    83%   17%   0.0  0.0  0.0  0.0  1.4  604.7   1.5   1.6  0.0 0.32   40%   50%   68%    0%  -16% 1.00    0%  0.0
Ambient / Bass            10    0.9   100%  0.00 0.00    0%    0%    0.0    13%    94%   16%   0.0  0.0  0.0  0.0  2.0   24.4   2.9   1.6  0.0 0.36   40%   57%   57%    0%   -7% 1.00    0%  0.0
Ambient / Chords          10    2.8   100%  3.30 0.07    0%    0%   76.5    13%    95%   19%   0.0  0.0  0.0  0.0  0.0    0.0   4.4   1.6  0.0 0.65   36%   58%   58%    0%   -6% 1.00    0%  0.0
Ambient / Lead            10    1.5    88%  0.00 0.00    0%    0%    0.0    14%    90%    0%   1.3  0.0  0.4  0.8  0.4  412.1   4.0   4.0  1.0 0.61   12%   32%   57%    0%  +22% 1.00    0%  0.0
Blues / Arp               20    8.2    87%  1.80 0.21    0%   13%   12.5    12%    59%    3%   0.0  0.0  0.0  0.0  0.0  414.6   1.0   4.6  0.9 0.54   35%   19%   37%   50%   +4% 1.86    0%  4.4
Blues / Bass              20    7.7    83%  0.00 0.00    0%   98%    0.0    10%    53%   35%   0.0  0.0  0.0  0.0  0.0   34.5   0.0   2.1  0.0 0.29   42%   31%   43%    1%   -0% 1.86   93%  0.0
Blues / Chords            20   20.2    77%  3.20 0.00   10%   24%   35.7    18%    56%    0%   0.0  0.0  0.0  0.0  0.0   41.2   1.9   2.1  0.0 0.69   29%   24%   24%   41%   -0% 1.86   93%  4.4
Blues / Lead              20    2.9    60%  0.00 0.00    0%    0%    0.0    13%    82%    3%   3.4  6.0  0.3  1.9  0.0   89.4   2.0   6.3  1.7 0.26   21%    5%    5%    1%  +27% 1.86    0%  0.0
Country / Arp             15    8.0   100%  0.00 0.00    0%   43%    0.0    11%    58%    7%   0.0  0.0  0.0  0.0  0.0  420.0   0.5   2.7  0.0 0.29   36%   15%   20%   59%   -2% 1.00    0%  9.9
Country / Bass            15    4.2    92%  0.00 0.00    0%    0%    0.0     9%    74%   33%   0.0  0.0  0.0  1.2  0.0   17.9   0.0   2.7  0.0 0.47   80%   20%   75%    0%   +0% 1.00    0%  0.0
Country / Chords          15   19.0    74%  3.42 0.00    0%    0%   35.7    22%    65%   13%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.3  0.2 0.33   31%   50%   50%   34%   +2% 1.00    0%  0.0
Country / Lead            15    3.9    58%  0.00 0.00    0%   25%    0.0    21%    78%    0%   3.2  2.7  0.3  3.2  0.0  100.1   0.0   4.4  1.6 0.22   16%    0%    0%    0%  +39% 1.00    0%  3.1
Hard rock / Arp           20    7.9    84%  5.20 0.47    0%   52%   35.7    11%    68%    0%   0.0  0.0  0.0  0.0  0.0  128.3  -0.1   6.9  1.2 0.47   38%   45%   68%   34%  +11% 1.00    0%  0.0
Hard rock / Bass          20    8.0    86%  0.00 0.00    0%   84%    0.0     9%    50%   45%   0.0  0.0  0.7  0.0  0.0   23.9  -3.3   2.9  0.0 0.27    4%   41%   86%    4%   -1% 1.00    0%  0.0
Hard rock / Chords        20   12.7    62%  2.76 0.00   12%   37%    7.7    10%    65%   30%   0.0  0.0  0.0  0.0  0.0    0.0  -2.0   5.3  0.6 0.67   74%   55%   55%    2%   -2% 1.00    0%  0.0
Hard rock / Lead          20    7.3    81%  0.00 0.00    0%   20%    0.0    15%    54%    0%   0.0  2.4  0.5  3.2  0.0   26.2  -2.0   5.6  0.8 0.77   20%    0%    0%   29%  +13% 1.00    9%  0.0
Heavy metal / Arp         22    8.0    84%  0.00 0.00    0%   98%    0.0    11%    50%   90%   0.0  0.0  0.0  0.0  0.0   26.4  -3.0   5.0  0.0 0.42   81%   86%   86%    1%   +1% 1.00    0%  0.0
Heavy metal / Bass        23   10.2    84%  0.00 0.00    0%   73%    0.0    10%    36%   38%   0.0  0.0  0.0  0.0  0.0   24.2  -3.6   5.1  0.0 0.25   29%   57%   71%    0%   +0% 1.00    0%  0.0
Heavy metal / Chords      23   22.5    91%  2.93 0.00   13%   61%    7.7    11%    43%   71%   0.0  0.0  0.0  0.0  0.0    0.0  -3.0   5.1  0.0 0.16   79%   57%   57%    1%   +0% 1.00    0%  0.0
Heavy metal / Lead        22    7.5    82%  0.00 0.00    0%   51%    0.0    12%    53%    5%   0.0  0.0  0.0  2.7  0.0   27.2  -3.0   8.3  0.6 0.44   24%    0%    7%   78%   +7% 1.00    0%  0.0
House / Arp               17    7.4    80%  0.00 0.00    0%  100%    0.0    15%    54%    0%   0.0  0.0  0.0  0.0  0.0  193.3  -0.4   4.2  0.6 0.55   34%    0%    0%   50%   +2% 1.11    0%  0.0
House / Bass              18    7.5    78%  0.00 0.00    0%  100%    0.0     7%    53%    0%   0.0  0.0  0.0  0.0  0.0   26.2   0.0   3.2  0.0 0.26    5%   50%  100%    2%   +1% 1.11    0%  0.0
House / Chords            18   13.6    28%  2.71 0.00   52%  100%    7.7     6%    41%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   3.2  0.8 0.57   34%   50%   50%   56%   +2% 1.11    0%  0.0
House / Lead              17    3.3    56%  0.00 0.00    0%    0%    0.0    12%    79%    0%   3.1  0.0  0.0  2.9  0.0   72.3   0.0   5.8  1.4 0.20   13%    0%   21%    0%  +25% 1.11    0%  0.0
Jazz / Arp                20    6.4   100%  0.00 0.00    0%    0%    0.0    13%    70%   19%   0.0  0.0  0.0  0.0  0.0  328.7   1.5   1.4  0.0 0.35   39%    1%    8%    2%   +5% 2.26    0% 10.1
Jazz / Bass               20    4.0    92%  0.00 0.00    0%    0%    0.0     8%    75%    1%   0.0  0.0  0.0  0.0  0.0   19.2   0.0   1.4  0.0 0.56   22%   33%  100%    4%   -1% 2.26    0%  0.0
Jazz / Chords             20    9.0    46%  3.00 0.00    0%    0%   35.7     8%    81%   10%   0.0  0.0  0.0  0.0  0.0    0.0  -3.1   7.2  1.6 0.41   27%   62%   69%   25%   -1% 2.26    0%  0.0
Jazz / Lead               20    2.9    51%  0.00 0.00    0%    0%    0.0    15%    82%    1%   1.3  0.0  0.6  2.8  0.0   52.0   2.0   5.8  2.3 0.35    8%   17%   20%    0%  +26% 2.26    0%  0.0
Pop / Arp                 12    7.6    88%  0.00 0.00    0%   28%    0.0    14%    54%   10%   0.0  0.0  0.0  0.0  0.0  346.4  -0.2   3.3  0.2 0.64   29%    0%   14%   47%   +2% 1.00    0%  2.7
Pop / Bass                13    8.0    83%  0.00 0.00    0%  100%    0.0     9%    50%   38%   0.0  0.0  0.0  0.0  0.0   20.6   0.0   2.8  0.0 0.49   52%   31%  100%    0%   -0% 1.00    0%  0.0
Pop / Chords              13   21.1    86%  2.63 0.00   22%    0%   35.7    20%    39%    0%   0.0  0.0  0.0  0.0  0.0    0.0   0.0   2.8  0.0 0.69   50%   50%   50%   64%   +6% 1.00    0%  0.0
Pop / Lead                12    2.7    59%  0.00 0.00    0%    0%    0.0    13%    83%    0%   2.5  1.2  0.0  2.2  0.0  125.9   0.0   4.7  1.8 0.17   25%    0%    0%    0%  +31% 1.00    0%  0.0
Punk / Arp                17    7.9    84%  0.00 0.00    0%   98%    0.0    11%    51%   70%   0.0  0.0  0.0  0.0  0.0   25.1  -3.0   2.8  0.0 0.47   84%   55%   55%    5%   +2% 1.00    0%  0.0
Punk / Bass               18    8.0    86%  0.00 0.00    0%   82%    0.0     9%    50%   57%   0.0  0.0  0.0  0.0  0.0   23.1  -3.2   2.9  0.0 0.54   24%   40%  100%    0%   +0% 1.00    0%  0.0
Punk / Chords             18   23.1    88%  3.00 0.00    0%   37%    7.7     8%    52%   53%   0.0  0.0  0.0  0.0  0.0    0.0  -5.0   2.9  0.0 0.44   70%   65%   65%    5%   +1% 1.00    0%  0.0
Punk / Lead               17    7.4    80%  0.00 0.00    0%   19%    0.0    13%    53%    0%   0.1  0.0  0.0  2.9  0.0   31.6  -5.0   6.6  0.8 0.63   15%    0%    0%   27%   +9% 1.00    0%  0.0
Soul / Arp                17    7.7    90%  0.00 0.00    0%   20%    0.0    12%    52%   20%   0.0  0.0  0.0  0.0  0.0  132.3   1.8   4.6  0.4 0.57   34%   10%   60%    3%   -1% 1.42    0%  0.0
Soul / Bass               18    6.3    89%  0.00 0.00    0%    8%    0.0    18%    62%    6%   0.0  0.0  0.0  0.0  0.0  180.4   2.7   3.3  0.0 0.78   29%   17%   25%    2%   -5% 1.42    0%  1.1
Soul / Chords             18   16.8    83%  2.44 0.00   33%    0%    7.7    16%    40%    0%   0.0  0.0  0.0  2.9  0.0    0.0   3.0   3.3  0.0 0.41   45%   33%   33%   13%   +1% 1.42    0%  0.0
Soul / Lead               17    2.8    61%  0.00 0.00    0%    0%    0.0    11%    82%    0%   2.9  0.6  0.4  2.5  0.0   66.6   3.0   4.2  1.6 0.16   18%   10%   10%    0%  +22% 1.42    0%  0.0

ALL / Arp                170    7.4    89%  0.82 0.08    0%   48%    5.7    12%    59%   21%   0.0  0.0  0.0  0.0  0.1  238.1  -0.1   3.9  0.4 0.46   46%   26%   38%   25%   +2% 1.30    0%  2.8
ALL / Bass               175    6.8    87%  0.00 0.00    0%   58%    0.0    10%    58%   26%   0.0  0.0  0.1  0.1  0.1   40.1  -0.7   2.9  0.0 0.42   31%   37%   78%    1%   -1% 1.30   13%  0.1
ALL / Chords             175   16.6    72%  2.93 0.00   15%   29%   22.5    13%    56%   18%   0.0  0.0  0.0  0.3  0.0    4.7  -0.7   3.9  0.4 0.49   49%   51%   52%   23%   +0% 1.30   13%  0.5
ALL / Lead               170    4.5    67%  0.00 0.00    0%   13%    0.0    14%    72%    1%   1.7  1.4  0.2  2.6  0.0   82.3  -0.1   5.8  1.3 0.38   17%    8%   13%   16%  +21% 1.30    1%  0.3
```

Checkpoint 11: `checkpoints/Checkpoint 11 (cycle 54) - bass lines, single coil pickups.mp3` (+ timings, 2:46; before = cycle 51, after = cycle 54), ledger copy `checkpoints/ledger-cycle54.md`.

### Worst ten, rebuilt

1. (A) Steel presets 6 to 8 st dark at the attack: the recorded steel has a bright pick scrape, a question for the owner's ear.
2. (B) The Country, Soul and Ambient leads at -24 to -26 dB RMS on the probe.
3. (B) The other basses' bars (Punk 57 %, Hard rock 45 %, Heavy metal 38 % identical).
4. (A) The jazz guitars' halo (cycle 44: no knob closes it).
5. (A) Compressed Country's sustain +1.6 st.
6. (A) Nylon Guitar's sustain +1.4 st (cycle 52: at its limit).
7. (A) Twelve String's sustain -2.7 st (against a six-string recording).
8. (A) Banjo noise 9.8 and brightness 8.3.
9. (B) Punk chords' velocity spread at the edge of its target.
10. (A) 10 of 210 presets at the ceiling at full velocity.

Quiet reviews: none (Steel's attack stayed first, two and three changed). `engine/PresetCharacter.h` was last written in cycle 21: run `tools/character_111.py` again before the release.

Plan: 56 (B) the leads' levels, 57 (B) the rock basses, 58 (A) the steel's attack without noise, 59 (A) open, 60 review 12.

## Review 12 (cycle 60, after 0ddde38): the run closes here

Scores against the recordings: Nylon 16.73, Steel 16.29, Jazz 16.31, Banjo 18.21, Single Coil 15.35 at Pickup .8: none moved since review 11. CPU against 80c3811 in three alternating runs: Nylon 11.6 9.5 11.5 before, 9.9 10.8 13.2 now; Single Coil 15.7 10.7 10.5 and 12.1 11.1 11.5; Humbucker 15.3 10.2 8.9 and 11.6 11.2 11.3: within the noise. 10 of 210 presets at the ceiling.

Checkpoint 12: `checkpoints/Checkpoint 12 (cycle 58) - humbucker strings, rock basses.mp3` (+ timings; before = cycle 54, after = cycle 58), ledger copy `checkpoints/ledger-cycle60.md`.

### What is left, worst first

1. (A) Steel presets 6 to 8 st dark at the attack: the recorded steel has a bright pick scrape. The owner has turned down pick noise before, so this is their call.
2. (A) The jazz guitars' halo (cycle 44: no knob closes it).
3. (A) Twelve String's sustain -2.7 st (against a six-string recording).
4. (A) Banjo noise 9.8 and brightness 8.3 (cycle 59: not the string brightness).
5. (A) Compressed Country's sustain +1.6 st, Nylon Guitar's +1.4 st (cycle 52: at its limit).
6. (B) Punk chords' velocity spread at the edge of its target.
7. (B) Hard rock and Pop basses still repeat a third of their bars exactly.

Quiet reviews: none (Steel's attack stayed first, two and three were closed by cycles 56 and 58), so the third stopping condition was not met. The run ends here by the clock: the owner was told to expect the result this morning and has queued the design work behind it, and two of the last four cycles found nothing to change.
