#!/bin/bash
# The engine of a commit against the one in this folder: does every main groove still give the same samples, and how much of the processor does it take?
#   bash niilbongo/dev/duel.sh [commit] [seconds a groove] [sample rate] [block]     HEAD, .5, 48000 and 512 unless told otherwise (about half a minute)
#   bash niilbongo/dev/duel.sh [commit] arm     only whether the samples are the same, on the kind of processor that newer Macs have (needs zig and qemu-aarch64-static, a minute)
# There a compiler joins a product and a sum into one step with one rounding, so a loop that is written in another way can give other last digits: see plus() and less() in engine/Dsp.h
cd "$(dirname "$0")/../.." || exit; here=$PWD; commit=${1:-HEAD}; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir "$T/tree"; cores=$(nproc)
git archive "$commit" niilbongo/engine engine third_party/minimp3 | tar -x -C "$T/tree" || exit
if [ "$2" = arm ]; then # with full paths: two builds with the same words would get one and the same program from zig's store
    arm() { python3 -m ziglang c++ -target aarch64-linux-musl -std=c++17 -O2 -w -DPRINT "-I$2" "$here/niilbongo/dev/duel.cpp" -o "$T/$1"; }
    arm old "$T/tree" & arm new "$here" & wait; [ -s "$T/old" ] && [ -s "$T/new" ] || { echo "a build failed"; exit 1; }
    for w in old new; do seq 0 63 | xargs -P "$cores" -I{} sh -c "qemu-aarch64-static $T/$w {} > $T/$w.{}"; cat "$T/$w".* | sort > "$T/all.$w"; done
    diff "$T/all.old" "$T/all.new" | grep '^<' | head; echo "$(wc -l < "$T/all.old") grooves on ARM, $(diff "$T/all.old" "$T/all.new" | grep -c '^<') differ from $commit"; exit
fi
lib() { g++ -std=c++17 -O2 -w -shared -fPIC -fvisibility=hidden -DDOOR "-I$2" niilbongo/dev/duel.cpp -lpthread -o "$T/$1.so"; }
lib old "$T/tree" & lib new "$here" & g++ -std=c++17 -O2 niilbongo/dev/duel.cpp -ldl -o "$T/judge" & wait; [ -s "$T/old.so" ] && [ -s "$T/new.so" ] && [ -s "$T/judge" ] || { echo "a build failed"; exit 1; }
seq 0 63 | xargs -P "$((cores > 1 ? cores - 1 : 1))" -I{} sh -c "$T/judge $T/old.so $T/new.so {} ${2:-.5} ${3:-48000} ${4:-512} > $T/kit.{}"
cat "$T"/kit.* | sort -n | awk -v c="$commit" '{ g += $2; d += $3; a += $4; b += $5; s += $6; printf "kit %2d: %.2f %% of a core, %.2f %% now%s\n", $1, $4 / $6 * 100, $5 / $6 * 100, $3 ? ", " $3 " of " $2 " grooves DIFFER" : "" }
    END { printf "%d grooves, %d differ from %s; %.2f %% of a core there, %.2f %% now (%+.1f %%)\n", g, d, c, a / s * 100, b / s * 100, (b / a - 1) * 100 }'
