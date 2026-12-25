#!/bin/bash
# Do projects saved by an older version still sound as that version played them? usage: bash niilbongo/dev/old.sh <commit or tag>   (about a minute)
# The older engine makes projects of all its kits and plays them, today's engine opens and plays the same ones, and every sample is compared.
# niilbongo-v1.0.11 is the last version that was published before 1.0.14. It prints the lines that differ, then how many.
cd "$(dirname "$0")/../.." || exit; [ -n "$1" ] || { sed -n 2p "$0"; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir "$T/old" "$T/projects"
git archive "$1" niilbongo/engine engine third_party/minimp3 | tar -x -C "$T/old" || exit
B="g++ -std=c++17 -O2 -w"
case $1 in *v1.0.15) N=-DLAST_NOISE=6;; esac # the noise types its window offered
(cd "$T/old" && $B $N -I. "$OLDPWD/niilbongo/dev/old.cpp" -lpthread -o "$T/a") & ($B -I. niilbongo/dev/old.cpp -lpthread -o "$T/b") & wait
case $1 in *v1.0.[0-9]|*v1.0.1[0-3]) G=no-grooves;; esac # up to 1.0.13 the grooves themselves were written anew from version to version
"$T/a" make "$T/projects" && "$T/a" play "$T/projects" $G > "$T/a.txt" && "$T/b" play "$T/projects" $G > "$T/b.txt" && [ -s "$T/a.txt" ] || { echo "a build or a run failed"; exit 1; }
diff "$T/a.txt" "$T/b.txt" | grep '^[<>]' | head -20; echo "$(wc -l < "$T/a.txt") sounds of projects saved by $1, $(diff "$T/a.txt" "$T/b.txt" | grep -c '^>') differ"
