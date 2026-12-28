#!/bin/bash
# The release's two videos (the owner, 2026-12-28: with every release), made after the reel:
#   VIDEO=$PWD/plan.json bash dev/reel.sh reel ; bash dev/video.sh reel plan.json video     ->  TapparSAW-<version>-Demo-reel.mp4 (the whole reel, 1920 x 1080) and -Short.mp4 (1080 x 1920, under a minute)
# The window in them is the real one, built for Windows here and run in Wine (tools/film.cpp), so a new look or a moved knob is in the next video by itself; the frame around it is tools/video.py.
# What the short plays stands in the reel's list, tools/site_<xy>.txt: "# short: A, B, C".
# Needs wine, Xvfb, ffmpeg, python3 with numpy, Pillow and ziglang. Six minutes on four cores.
set -euo pipefail
[ $# = 3 ] || { sed -n 2,7p "$0"; exit 1; }
ROOT=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$3"; REEL=$(cd "$1" && pwd); PLAN=$(realpath "$2"); OUT=$(cd "$3" && pwd); cd "$ROOT"
V=$(sed -n 's/^project(TapparSAW VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt); LIST=tools/$(sed -n 's/^REEL=${2:-\([a-z0-9_]*\)}.*/\1/p' dev/reel.sh).txt
T=$(mktemp -d); X=; trap '[ -z "$X" ] || kill "$X"; rm -rf "$T"' EXIT; jobs=()
for f in tools/film.cpp ui/Panel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp; do
    python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w '-DPRODUCT_NAME="TapparSAW"' -I. -c "$f" -o "$T/$(basename "$f").o" & jobs+=($!)
done
for j in "${jobs[@]}"; do wait "$j"; done
python3 -m ziglang c++ -target x86_64-windows-gnu "$T"/*.o -lgdi32 -luser32 -lgdiplus -lole32 -lcomdlg32 -lshell32 -lwinmm -ladvapi32 -luuid -o "$T/film.exe"
export DISPLAY=:19; Xvfb :19 -screen 0 3000x1800x24 > /dev/null 2>&1 & X=$!; sleep 2; kill -0 "$X" # a screen of its own: others are too small, and an old one's socket stays behind when it is gone
env -i PATH=/usr/bin:/bin HOME="$HOME" DISPLAY=:19 WINEDEBUG=-all timeout 180 wineboot -i > /dev/null 2>&1 || true # Wine's own folder, once and not by three films at the same time
for how in tall wide; do python3 tools/video.py "$REEL/TapparSAW-$V-Demo-reel.mp3" "$PLAN" "$T/film.exe" "$OUT" "$V" "$LIST" $how; done
