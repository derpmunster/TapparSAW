#!/bin/bash
# The release zips, made by GitHub's build (.github/workflows/build.yml) from the two systems' build/out folders:
#   bash dev/zips.sh <folder for the zips> <Windows build/out, or -> <Mac build/out, or ->
# TapparSAW-<version>-Windows.zip: FL Studio, VST3, Standalone, Axechops MIDI, the guide, LICENSE, CREDITS.md, the font's license.
# TapparSAW-<version>-Mac.zip:     FL Studio, VST3 (universal, signed ad hoc), Axechops MIDI, the guide, LICENSE, CREDITS.md, the font's license.
# What is in a zip is also what its installer installs: the build unpacks it and hands the folder to installer/ (see installer/README.md).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/^project(TapparSAW VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
g++ -std=c++17 -O2 -w "$ROOT/tools/chopmidi_19.cpp" -o "$T/chopmidi"
"$T/chopmidi" "$T/Axechops MIDI" > /dev/null
pack() { # system, its build/out, the parts of it that ship
    local os=$1 from=$2; shift 2; [ "$from" = - ] && return; local d="$T/$os"; mkdir -p "$d"
    for p in "$@"; do cp -a "$from/$p" "$d/"; done
    cp -a "$T/Axechops MIDI" "$ROOT/LICENSE" "$ROOT/CREDITS.md" "$ROOT/docs/TapparSAW Users Guide.pdf" "$d/"
    cp -a "$ROOT/ui/fonts/OFL.txt" "$d/Font license.txt" # the window's typeface is inside the plugins, and its license goes along
    rm -f "$OUT/TapparSAW-$V-$os.zip"; (cd "$d" && zip -qry -X "$OUT/TapparSAW-$V-$os.zip" .)
    echo "TapparSAW-$V-$os.zip: $(find "$d" -type f | wc -l) files, $(du -k "$OUT/TapparSAW-$V-$os.zip" | cut -f1) KB"
}
pack Windows "$2" "FL Studio" VST3 Standalone
pack Mac "$3" "FL Studio" VST3
