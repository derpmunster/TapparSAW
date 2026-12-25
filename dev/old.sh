#!/bin/bash
# Do projects saved by a published version still sound the same? bash dev/old.sh <tag> [preset names…]       (about a minute and a half on four cores; see dev/bench/old117.cpp)
# Each line is a preset that differs: level against the old version and how loud the difference is, for a note, short notes, a chord and a phrase. Guitars, basses and acoustic pianos were
# changed on purpose in 1.16, also in older projects.
#   WILD=1 bash dev/old.sh v1.16.0        a careless player instead: overlapping keys, bend, wheel, pedal, knobs and lists that the song turns, blocks of any length (dev/bench/old117.cpp)
#   WILD=1 KINDS=511 bash dev/old.sh v1.15.0        the same for versions before 1.16, without the list of instruments, in which the song might pick a guitar
#   LIST=1 bash dev/old.sh v1.16.0        the presets of its list against the same names in this one's: does a sound with the same settings still sound the same? (a minute and a half)
cd "$(dirname "$0")/.." || exit; T=$1; shift; D=/tmp/old/$T; mkdir -p "$D"; [ -d "$D/engine" ] || git archive "$T" engine | tar x -C "$D" || exit 1
F="-std=c++17 -O2 -w"; C=(); for f in Imprints Bodies; do [ -f "$D/$f.before.o" ] || g++ $F -Dengine=before -c "$D/engine/$f.cpp" -o "$D/$f.before.o" & C+=($!); g++ $F -c engine/$f.cpp -o "$D/$f.now.o" & C+=($!); done; g++ $F -c engine/AudioFile.cpp -o "$D/AudioFile.now.o" & C+=($!)
grep -q InsModel "$D/engine/Params.h" || F="$F -DNO_INSTRUMENTS"; g++ $F -I. -DOLD="\"$D/engine/Instrument.h\"" -c dev/bench/old117.cpp -o "$D/old117.o" & C+=($!); for c in "${C[@]}"; do wait "$c" || exit 1; done
g++ "$D"/*.o -lpthread -o "$D/old117" || exit 1
if [ $# -gt 0 ]; then "$D/old117" 0 1 "$@"; exit; fi
N=$(nproc); for i in $(seq 0 $((N - 1))); do "$D/old117" "$i" "$N" > "$D/out.$i" & done; wait
if [ -n "$LIST" ]; then cat "$D"/out.? | grep -v "^==" | sort; cat "$D"/out.? | grep "^==" | awk '{s+=$2; o+=$(NF-1)} END {print "== " s " as they were, " o " not"}'; exit; fi
cat "$D"/out.? | grep -v "^==" | sort; cat "$D"/out.? | grep "^==" | awk '{s+=$2; q+=$8; gsub(/\(/,"",$8); si+=$8; o+=$(NF-1)} END {print "== " s " the same to the sample, " o " not"}'
