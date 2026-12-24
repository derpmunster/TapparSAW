#!/bin/bash
# NiilBongo's release zips, made by GitHub's build (.github/workflows/build.yml) from the two systems' build/out-niilbongo folders:
#   bash niilbongo/dev/zips.sh <folder for the zips> <Windows build/out-niilbongo, or -> <Mac build/out-niilbongo, or ->
# NiilBongo-<version>-Windows.zip: FL Studio, VST3, Standalone, MIDI grooves, the guide, READ ME, LICENSE, CREDITS, the font's licence.
# NiilBongo-<version>-Mac.zip:     FL Studio, VST3 (universal, signed ad hoc), MIDI grooves, the guide, READ ME, LICENSE, CREDITS, the font's licence.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/.*CFBundleShortVersionString<\/key><string>\([0-9.]*\)<.*/\1/p' "$ROOT/niilbongo/vst3/Info.plist.in")
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
# The MIDI files come from the synth's own writer (since 1.1.0), so they are what dragging a groove out of the window gives: with its feel, notes as long as
# its hits, and no closed hat on an open one. grooves.py wrote them from 1.0.9 on without all that.
g++ -std=c++17 -O2 -w -I"$ROOT" "$ROOT/niilbongo/tools/midifiles.cpp" -lpthread -o "$T/midifiles"
N=$("$T/midifiles" "$T/MIDI grooves" | sed -n 's/^\([0-9]*\) files$/\1/p')
[ "$N" = "$(find "$T/MIDI grooves" -name '*.mid' | wc -l | tr -d ' ')" ] || { echo "MIDI files: two grooves with one name"; exit 1; }
N=$(python3 -c "print(f'{$N:,}')")
[ -f "$ROOT/docs/NiilBongo Users Guide.pdf" ] || { echo "no guide PDF in docs/"; exit 1; }
pack() { # system, its build/out-niilbongo, the parts of it that ship
    local os=$1 from=$2; shift 2; [ "$from" = - ] && return; local d="$T/$os"; mkdir -p "$d"
    for p in "$@"; do cp -a "$from/$p" "$d/"; done
    find "$d" \( -name '*.pdb' -o -name '*.lib' -o -name '*.exp' -o -name '*.ilk' \) -delete
    cp -a "$T/MIDI grooves" "$ROOT/LICENSE" "$ROOT/docs/NiilBongo Users Guide.pdf" "$d/"
    cp "$ROOT/niilbongo/CREDITS.md" "$d/CREDITS.txt"
    cp -a "$ROOT/ui/fonts/OFL.txt" "$d/Font licence.txt" # the window's typeface is inside the plugins, and its licence goes along
    sed "s/{V}/$V/g; s/{N}/$N/g" "$ROOT/niilbongo/dist/READ ME $os.txt" > "$d/READ ME.txt"
    rm -f "$OUT/NiilBongo-$V-$os.zip"; (cd "$d" && zip -qry -X "$OUT/NiilBongo-$V-$os.zip" .)
    echo "NiilBongo-$V-$os.zip: $(find "$d" -type f | wc -l) files, $(du -k "$OUT/NiilBongo-$V-$os.zip" | cut -f1) KB"
}
pack Windows "$2" "FL Studio" VST3 Standalone
pack Mac "$3" "FL Studio" VST3
