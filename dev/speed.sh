#!/bin/bash
# Is the synth lighter or heavier than it was? bash dev/speed.sh <tag or commit> [more of them]        (a minute for each version to build, then half a minute)
# Plays every eighth preset with the engine of each version and with the one that stands here, built by this machine's compiler with the flags of a release, and says how long each took: for every preset
# the best of three rounds that take turns, so that a busy machine hurts all of them alike. On GitHub's Windows and on Apple Silicon: the workflow's "look" with ["speed v1.16.0"] or ["mac-speed v1.16.0"].
# With a plus comes another compiler, where cmake knows it by that name: here+ClangCL is this version built by clang on Windows.
cd "$(dirname "$0")/.." || exit; D=build/speed; V=("$@" here)
for v in "${V[@]}"; do mkdir -p "$D/$v/tree/engine"
    r=${v%+*}; tool=(); [ "$r" = "$v" ] || tool=(-T "${v#*+}")
    if [ "$r" = here ]; then cp engine/* "$D/$v/tree/engine/"; elif [ ! -f "$D/$v/tree/engine/Synth.h" ]; then git archive "$r" engine | tar x -C "$D/$v/tree" || exit 1; fi
    grep -rq '"../third_party' "$D/$v/tree/engine" && mkdir -p "$D/$v/tree/third_party" && { [ "$r" = here ] && cp -r third_party/minimp3 "$D/$v/tree/third_party/" || git archive "$r" third_party/minimp3 | tar x -C "$D/$v/tree"; }
    cmake -S dev/bench/speed -B "$D/$v/build" "${tool[@]}" "-DTREE=$D/$v/tree" > "$D/$v/log.txt" 2>&1 && cmake --build "$D/$v/build" --config Release --parallel >> "$D/$v/log.txt" 2>&1 || { tail -20 "$D/$v/log.txt"; exit 1; }
done
for round in 1 2 3; do for v in "${V[@]}"; do "$D/$v/build/out/speed" 8 | tr -d '\r' > "$D/$v.$round.txt"; done; done
awk -F '\t' -v versions="${V[*]}" 'BEGIN { n = split(versions, v, " ") }
    { file = FILENAME; sub(/.*speed\//, "", file); sub(/\.[123]\.txt$/, "", file); k = file SUBSEP $2; if (!(k in best) || $1 < best[k]) best[k] = $1; name[$2] = 1 }
    END { for (x in name) { all = 1; for (i = 1; i <= n; ++i) if (!((v[i], x) in best)) all = 0; if (!all) continue; ++count; for (i = 1; i <= n; ++i) { t = best[v[i], x]; sum[i] += t; if (t > most[i]) { most[i] = t; who[i] = x } } }
          for (i = 1; i <= n; ++i) printf "%-10s %5.2f %% of a core for a chord, %4.1f %% less than the first; the dearest: %s, %.1f %%\n", v[i], sum[i] / count / 1.5 * 100, (1 - sum[i] / sum[1]) * 100, who[i], most[i] / 1.5 * 100; print count " presets that all have" }' $(for v in "${V[@]}"; do echo "$D/$v".{1,2,3}.txt; done)
