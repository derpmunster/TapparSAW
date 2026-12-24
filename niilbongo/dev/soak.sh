#!/bin/bash
# The fault hunt: soak.sh [steps] [first seed] [runs] [checked], or soak.sh every
# soak.cpp plays, turns, loads and breaks things at random, four runs at a time. "checked" builds it with the compiler's own checks for memory
# and undefined behaviour (some fifteen times slower). A run with a fault says so, with the last things it did, and can be played again by its seed.
# "every" leaves nothing to chance: each groove, each pad and each knob once, in order (4 minutes).
cd "$(dirname "$0")/../.." || exit 1
steps=${1:-3000} first=${2:-1} runs=${3:-8} how=${4:-plain}; [ "$1" = every ] && how=every; out=${TMPDIR:-/tmp}/niilbongo-soak; mkdir -p "$out"
flags="-O2"; [ "$how" = checked ] && flags="-O1 -g -DSOAK_CHECKED -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
g++ -std=c++17 $flags -w -I. niilbongo/dev/soak.cpp -lpthread -o "$out/soak-$how" || exit 1
if [ "$how" = every ]; then for p in 0 1 2 3; do "$out/soak-$how" every $p 4 > "$out/every$p.txt" 2>&1 & done; wait; cat "$out"/every?.txt | cut -c1-200; ! grep -qE "FAULT" "$out"/every?.txt; exit; fi
seq "$first" $((first + runs - 1)) | xargs -P 4 -I{} sh -c '"$0/soak-$1" {} "$2" > "$0/{}.txt" 2>&1; [ $? -gt 1 ] && echo "seed {}: CRASHED" >> "$0/{}.txt"; true' "$out" "$how" "$steps"
bad=0; for s in $(seq "$first" $((first + runs - 1))); do grep -hE "FAULT|ERROR|runtime error|^seed" "$out/$s.txt" | cut -c1-200; grep -qE "FAULT|ERROR|runtime error|CRASHED" "$out/$s.txt" && bad=1; done; exit $bad
