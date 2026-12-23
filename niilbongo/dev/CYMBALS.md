# NiilBongo 1.0.14: every cymbal before and after

Before is 1.0.13. All 71 cymbal pads play the new cymbals (`engine/Bronze.h`); Eetu heard and passed them in three files on 23 December 2026 (01:34, 03:23 and 08:51 UTC). Measured by `niilbongo/tools/audit/cymbals.cpp`, at full velocity, dry.

- **Drone**: how far the strongest note stands over its surroundings half a second in, in dB. The prompt's limit is 30 for a crash and 40 for rides and bells.
- **Middle**: 500 to 3000 Hz half a second in, against its loudest moment, in dB. Not for cymbals that swell up to their strike.
- **Hard/soft**: how many times brighter a full stroke is than one at 30 %. The limit is 1.5 for the acoustic kits' crashes; the machines' cymbals stay mostly level on purpose.
- **Mono**: what is lost when left and right are added up, in dB (3 at most). The machines' cymbals are mono.
- **Loudness** over the loudest 0.4 s is the same as before within 0.1 dB, but for two bells whose strike would have clipped: Synthwave's and Jazz's Ride Bell are 2.3 dB quieter.

| Kit | Pad | Cymbal | Drone | Middle | Hard/soft | Mono |
|---|---|---|---|---|---|---|
| House | Crash | Machine | 29 → 7 | -24 → -31 | 1.13 → 1.20 | 0 |
| House | Ride | Machine ride | 44 → 8 | -14 → -21 | 1.16 → 1.21 | 0 |
| House | Ride Bell | Machine ride | 54 → 20 | -23 → -28 | 1.24 → 1.54 | 0 |
| Techno | Crash | Short chip | 40 → 8 | -25 → -35 | 1.10 → 1.25 | 0 |
| Techno | Ride | Dry chip ride | 49 → 11 | -15 → -35 | 1.17 → 1.24 | 0 |
| Techno | Ride Dry | Dry chip ride | 50 → 0 | -24 → gone | 1.15 → 1.44 | 0 |
| Techno | Crash Reverse | Chip backwards | 25 → 8 | - | 1.10 → 1.09 | 0 |
| Trance | Crash | Long air | 34 → 9 | -18 → -32 | 1.15 → 1.17 | 0 |
| Trance | Ride | High ride | 49 → 6 | -12 → -17 | 1.18 → 1.15 | 0 |
| Trance | Crash Long | Endless air | 28 → 7 | -17 → -28 | 1.16 → 1.19 | 0 |
| Trance | Ride Bell | High ride | 54 → 24 | -23 → -23 | 1.24 → 1.61 | 0 |
| DnB | Crash | Tight 16 | 29 → 7 | -23 → -40 | 1.14 → 1.26 | 0 |
| DnB | Ride | Tight ride | 49 → 6 | -16 → -32 | 1.17 → 1.25 | 0 |
| DnB | Ride Bell | Tight ride | 54 → 15 | -23 → -37 | 1.24 → 1.52 | 0 |
| DnB | Crash Short | Tight 14 | 33 → 8 | -36 → -50 | 1.10 → 1.23 | 0 |
| Jungle | Crash | Old break | 30 → 8 | -24 → -31 | 1.14 → 1.48 | 0 |
| Jungle | Ride | Old break ride | 53 → 9 | -12 → -28 | 1.17 → 1.53 | 0 |
| Jungle | Ride Ping | Old break ride | 43 → 10 | -18 → -35 | 1.18 → 1.62 | 0 |
| Jungle | Crash Trash | Trash break | 24 → 7 | -12 → -20 | 1.13 → 1.33 | 0 |
| Hip-Hop | Crash | Dusty 18 | 30 → 8 | -24 → -22 | 1.15 → 1.38 | 0 |
| Hip-Hop | Ride | Dusty ride | 52 → 7 | -14 → -11 | 1.19 → 1.46 | 0 |
| Hip-Hop | Crash Dusty | Dusty 16 | 27 → 8 | -25 → -37 | 1.15 → 1.25 | 0 |
| Trap | Crash | Electric | 28 → 8 | -22 → -21 | 1.14 → 1.16 | 0 |
| Trap | Ride | Electric ride | 49 → 7 | -16 → -31 | 1.17 → 1.21 | 0 |
| Trap | Reverse Crash | Air backwards | 23 → 10 | - | 1.06 → 1.10 | 0 |
| Synthwave | Crash | 8-bit | 28 → 7 | -21 → -28 | 1.14 → 1.39 | 0 |
| Synthwave | Ride | Clear 8-bit ride | 48 → 7 | -15 → -10 | 1.16 → 1.30 | 0 |
| Synthwave | Crash Shimmer | Shimmer | 37 → 7 | -18 → -21 | 1.13 → 1.29 | 0 |
| Synthwave | Ride Bell | Clear 8-bit ride | 54 → 10 | -23 → -17 | 1.24 → 1.55 | 0 |
| Electro | Crash | Spark | 27 → 7 | -20 → -39 | 1.13 → 1.18 | 0 |
| Electro | Ride | Spark ride | 49 → 9 | -15 → -23 | 1.17 → 1.11 | 0 |
| Electro | Ride Bell | Spark ride | 54 → 16 | -23 → -36 | 1.24 → 1.72 | 0 |
| Breakbeat | Crash | Funk 16 | 28 → 8 | -21 → -35 | 1.13 → 1.77 | 0 |
| Breakbeat | Ride | Funk ride | 48 → 7 | -14 → -25 | 1.17 → 1.57 | 0 |
| Breakbeat | Ride Bell | Funk ride | 52 → 12 | -22 → -31 | 1.25 → 1.80 | 0 |
| Breakbeat | Crash Splash | Funk splash | 30 → 7 | -32 → -22 | 1.10 → 1.38 | 0 |
| Lo-fi Chill | Crash | Tape | 27 → 6 | -19 → -18 | 1.17 → 1.18 | 0 |
| Lo-fi Chill | Ride | Tape ride | 45 → 6 | -11 → -13 | 1.19 → 1.37 | 0 |
| Lo-fi Chill | Ride Dark | Tape ride | 53 → 6 | -9 → -12 | 1.14 → 1.38 | 0 |
| Pop Rock | Crash | 17 inch | 28 → 6 | -18 → -31 | 1.15 → 2.02 | -2.3 |
| Pop Rock | Ride | 22 inch ride | 45 → 6 | -11 → -10 | 1.17 → 2.10 | -1.8 |
| Pop Rock | Crash 2 | 18 inch | 27 → 7 | -16 → -16 | 1.15 → 1.91 | -2.2 |
| Pop Rock | China | China 18 | 34 → 6 | -26 → -16 | 1.17 → 1.63 | -2.3 |
| Pop Rock | Splash | Splash 10 | 35 → 6 | -39 → -25 | 1.09 → 1.90 | -2.3 |
| Pop Rock | Ride Bell | 22 inch ride | 52 → 17 | -22 → -16 | 1.25 → 1.78 | -0.7 |
| Orchestral | Clash Cymbals | Clash pair | 30 → 5 | -22 → -14 | 1.11 → 2.49 | -2.7 |
| Orchestral | Suspended Cymbal | Soft roll | 28 → 22 | - | 1.13 → 1.22 | -2.6 |
| GM Acoustic | Crash | 16 inch | 27 → 7 | -19 → -34 | 1.14 → 1.92 | -2.3 |
| GM Acoustic | Ride | 20 inch ride | 54 → 6 | -11 → -14 | 1.17 → 2.11 | -1.5 |
| GM Acoustic | Chinese Cymbal | China thin | 34 → 7 | -26 → -20 | 1.17 → 1.60 | -2.2 |
| GM Acoustic | Ride Bell | 20 inch ride | 52 → 15 | -22 → -20 | 1.25 → 1.61 | -0.6 |
| GM Acoustic | Splash | Splash 11 | 32 → 7 | -36 → -29 | 1.09 → 2.81 | -2.2 |
| GM Acoustic | Crash 2 | 17 inch thin | 27 → 6 | -16 → -17 | 1.15 → 1.67 | -2.2 |
| GM Acoustic | Ride 2 | 22 inch ride | 53 → 6 | -9 → -10 | 1.18 → 2.07 | -1.8 |
| Jazz | Crash | Dark 19 | 29 → 6 | -20 → -14 | 1.15 → 1.89 | -2.3 |
| Jazz | Ride | Dark 21 ride | 53 → 6 | -9 → -9 | 1.18 → 1.90 | -2.1 |
| Jazz | Ride Sizzle | 20 inch ride | 52 → 6 | -8 → -9 | 1.18 → 1.92 | -2.1 |
| Jazz | Ride Bell | Dark 21 ride | 52 → 13 | -22 → -15 | 1.25 → 1.67 | -0.9 |
| Jazz | Splash | Splash 8 thin | 35 → 5 | -41 → -26 | 1.08 → 1.71 | -2.4 |
| Jazz | Crash Dark | Dark 20 | 29 → 4 | -19 → -8 | 1.20 → 1.71 | -2.2 |
| Jazz | Brush Ride | Dark 21 ride | 53 → 6 | -14 → -10 | 1.22 → 1.58 | -2.2 |
| Jazz | Ride Swish | Dark 21 ride | 43 → 6 | -63 → -18 | 1.02 → 1.11 | -0.4 |
| Jazz | Brush Crash | Dark 20 | 28 → 5 | -22 → -16 | 1.16 → 1.45 | -2.1 |
| Metal | Crash | Bright 18 | 28 → 5 | -19 → -17 | 1.15 → 1.75 | -2.2 |
| Metal | Ride | Bright ride | 54 → 4 | -11 → -15 | 1.17 → 1.81 | -1.1 |
| Metal | China | China loud | 29 → 6 | -23 → -21 | 1.14 → 2.16 | -2.3 |
| Metal | Crash 2 | Bright 19 | 32 → 6 | -23 → -23 | 1.12 → 1.47 | -2.2 |
| Metal | Splash | Splash 8 | 36 → 7 | -41 → -33 | 1.08 → 1.65 | -2.3 |
| Metal | Stack | Stack | 28 → 7 | -50 → -39 | 1.07 → 2.28 | -2.2 |
| Metal | Crash Choked | Choked 18 | 0 → 0 | gone → gone | 1.03 → 1.64 | -2.3 |
| Metal | Ride Bell | Bright ride | 52 → 16 | -22 → -21 | 1.25 → 1.55 | -0.5 |

## On the one, and out of the way

The first crash (pad A14) laid over the kick, with the snare one beat later at the tempo of the kit's first groove. Measured by `niilbongo/tools/audit/crashweight.cpp`.

- **With the kick**: how many times as loud the first 100 ms are with the crash as the kick alone.
- **Snare**: how far its first 80 ms stand over what is left of the crash, in its crack (1 to 4 kHz) and its wires (4 to 10 kHz), in dB. Higher is clearer.

| Kit | With the kick | Snare's crack | Snare's wires |
|---|---|---|---|
| House | 1.57 → 1.50 | 2.7 → 9.6 | 6.4 → 8.4 |
| Techno | 1.51 → 1.55 | 16.0 → 25.4 | 11.9 → 23.6 |
| Trance | 1.50 → 1.42 | -4.7 → 3.3 | 0.2 → 1.7 |
| DnB | 1.77 → 1.71 | 13.3 → 24.9 | 5.4 → 12.2 |
| Jungle | 1.63 → 1.70 | 14.1 → 17.9 | 7.3 → 13.3 |
| Hip-Hop | 1.64 → 1.59 | 21.3 → 16.2 | 12.6 → 9.6 |
| Trap | 1.86 → 1.71 | 10.9 → 12.5 | 6.1 → 6.8 |
| Synthwave | 1.67 → 1.54 | 3.7 → 3.8 | 6.9 → 4.1 |
| Electro | 1.76 → 1.68 | 2.6 → 18.9 | 4.9 → 17.9 |
| Breakbeat | 1.58 → 1.70 | 17.4 → 26.0 | 9.4 → 18.4 |
| Lo-fi Chill | 1.71 → 1.49 | 14.6 → 15.8 | 3.5 → 3.6 |
| Pop Rock | 1.69 → 1.69 | 13.6 → 19.8 | 6.0 → 9.8 |
| GM Acoustic | 1.63 → 1.53 | 15.0 → 27.8 | 7.3 → 17.2 |
| Jazz | 1.66 → 1.39 | 11.7 → 7.0 | 2.5 → -0.9 |
| Metal | 1.48 → 1.30 | 14.2 → 14.5 | 5.9 → 6.1 |

The snare after a crash is clearer than before in twelve kits of fifteen. In Hip-Hop, Synthwave and Jazz it is not: Hip-Hop's still stands 16 dB clear, Jazz has no backbeat, and in Synthwave the wires stand 4 dB over the crash instead of 7.
