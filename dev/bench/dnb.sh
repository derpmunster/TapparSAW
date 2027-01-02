#!/bin/bash
# All checks for drafts of drum and bass basses: bash dev/bench/dnb.sh <changes file> ["a phrase to try it in the mix"]. Needs /tmp/listening-play (python3 -c "import sys; sys.path.insert(0, 'dev/listening'); import pairs; pairs.player()")
# and cutoff117, loud117, clean117, edges117, alike117 and keys117 in /tmp; their build lines are at their tops.
cd "$(dirname "$0")/../.." || exit 1; export SYNTHS117=$(realpath "$1"); mapfile -t N < <(grep -v '^#' "$SYNTHS117" | grep '|' | cut -d'|' -f1); O=$(mktemp -d)
python3 dev/bench/dnb.py > $O/1 & python3 dev/bench/dnb.py -macros > $O/2 & [ -n "$2" ] && python3 dev/bench/dnb.py -mix "$2" > $O/3 &
/tmp/cutoff117 "${N[@]}" > $O/4; echo "limiter at full strength, aim under -42 (fifth number), then over 13 s" > $O/5; HARD=1 /tmp/loud117 "${N[@]}" > $O/5a; HARD=1 LONG=13 /tmp/loud117 "${N[@]}" > $O/5b; paste -d' ' $O/5a <(cut -d'|' -f5- $O/5b) >> $O/5; rm $O/5a $O/5b
/tmp/clean117 "${N[@]}" > $O/6; /tmp/edges117 "${N[@]}" > $O/7
wait; for f in $O/*; do cat $f; echo; done; rm -r $O
