# Ledger of 1.25, the Keys version

Work notes: what was measured, decided and left out. The plan is the build prompt of 2026-12-29 (rows 3, 5, 7 and 9: a drawbar organ with a rotary speaker, a clav, an electric grand, an electric sitar, about 46 presets). Working number 1.25.0. Baseline: 1.24.0 (a8cf019), 357 engine checks, 1,681 presets.

## A fault of 1.24.0, found on 2026-12-30 while reading how lists grow
- `lastThen()` had no length for the Instrument list of **1.16.0** (published 2026-12-24, replaced by 1.17.0 the day after). Such a project has flag 64, no flag 256 and no `LST1`; until 1.23 "as long as today" was right by luck (34 entries), and 1.24 made the list 36 long. Proven with states saved by 1.16.0's own engine: 25 of its 34 instruments opened as another one (Harp as Plucked Bass, Parlor Guitar as Single Coil Guitar, Bass Guitar as FM Bell). A project that was opened and saved in 1.24.0 keeps the wrong one.
- Every choice of every list saved by 1.10.2, 1.12.0, 1.13.0, 1.16.0, 1.20.0 and 1.23.0 was loaded: only this one was wrong. Fixed with `kInstruments116`.
- So that it can't happen again: `tests/lists-then.txt` holds how long every list was in ten published versions from 1.3 to 1.16, and `tests/state-116.bin` is a project saved by 1.16.0 itself with every list at its last entry. A list that grows without its old length in `lastThen()` fails the engine test.
