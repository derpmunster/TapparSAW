#!/bin/bash
# Do the older kits still play exactly the samples they played at a commit? usage: bash niilbongo/dev/same.sh <commit>   (about a minute)
# Older projects must sound as they did, so run it after every change of the engine. It prints the lines that differ, then how many.
cd "$(dirname "$0")/../.." || exit; [ -n "$1" ] || { sed -n 2p "$0"; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir "$T/old"
git archive "$1" niilbongo/engine engine third_party/minimp3 | tar -x -C "$T/old" || exit
B="g++ -std=c++17 -O2 -w"
(cd "$T/old" && $B -I. "$OLDPWD/niilbongo/dev/same.cpp" -lpthread -o "$T/a" && "$T/a" > "$T/a.txt") & ($B -I. niilbongo/dev/same.cpp -lpthread -o "$T/b" && "$T/b" > "$T/b.txt") & wait
[ -s "$T/a.txt" ] && [ -s "$T/b.txt" ] || { echo "a build failed"; exit 1; }
diff "$T/a.txt" "$T/b.txt" | grep '^[<>]' | head -20; echo "$(wc -l < "$T/a.txt") sounds, $(diff "$T/a.txt" "$T/b.txt" | grep -c '^>') differ from $1"
