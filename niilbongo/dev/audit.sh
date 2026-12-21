#!/bin/bash
# The long-run prompt's audits (Stage 0, 2026-12-21), run again after every stage to show before and after:
#   bash niilbongo/dev/audit.sh <out folder> [Groove MIDI Dataset folder, only to rebuild tools/audit/gmd_table.json]
# Writes grooves.txt, grooveaudit.csv/.txt, kits.txt + kitaudit.txt, mix_dry.txt + mix_states.txt + mixreport.txt, layering.txt. About 40 minutes on 4 cores.
set -euo pipefail
O=${1:?out folder}; mkdir -p "$O"; cd "$(dirname "$0")/../.."
B="engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread"; T=niilbongo/tools/audit
for t in groovedump kitaudit mixaudit layering; do g++ -std=c++17 -O2 -w -I. $T/$t.cpp $B -o "$O/$t"; done
[ -n "${2:-}" ] && python3 $T/gmd.py "$2"
"$O/groovedump" > "$O/grooves.txt"
python3 $T/grooveaudit.py "$O/grooves.txt" "$O/grooveaudit.csv" > "$O/grooveaudit.txt"
"$O/kitaudit" > "$O/kits.txt"; python3 $T/kitaudit.py "$O/kits.txt" "$O/grooves.txt" > "$O/kitaudit.txt"
"$O/mixaudit" 1 > "$O/mix_dry.txt"
"$O/mixaudit" 4 $(awk '/^G / && $2 < 4096 {print $2}' "$O/grooves.txt") > "$O/mix_states.txt"
python3 $T/mixreport.py "$O/mix_dry.txt" "$O/mix_states.txt" "$O/grooves.txt" > "$O/mixreport.txt"
# each percussion kit's first groove with three drum kits' first grooves it is meant to join
"$O/layering" 0:192 80:192 176:192 0:208 160:208 320:208 80:224 160:224 144:224 160:240 80:240 48:240 112:256 176:256 96:256 160:272 80:272 96:272 16:288 96:288 112:288 16:304 128:304 32:304 > "$O/layering.txt"
echo "done: $O"
