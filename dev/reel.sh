#!/bin/bash
# The demo reel and its timings, which every release carries next to the zips (the owner, 2026-12-22). GitHub's build makes them:
#   bash dev/reel.sh <folder>   ->  TapparSAW-<version>-Demo-reel.mp3 and TapparSAW-<version>-Demo-reel-timings.txt
# Every x.y version gets a reel of its own (dev/HANDOFF.md, "The demo reel"): write its two sources in tools/ and set the two names here.
# With RELEASE=true an old reel stops the build; otherwise it only warns. Needs g++, python3 with numpy, and ffmpeg.
set -euo pipefail
FOR=1.15         # the version this reel shows: 1.15.1 may use it too, 1.16 may not. 1.15 has 1.14's sounds, so it has 1.14's reel
REEL=reel_114    # tools/<this>.cpp renders the sections, tools/<this>.py puts them in order, levels them and writes the timings
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/^project(TapparSAW VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")
if [ "${V%.*}" != "$FOR" ]; then
    stale="TapparSAW $V still has the demo reel of $FOR. See dev/HANDOFF.md, \"The demo reel\""
    if [ "${RELEASE:-false}" = true ]; then echo "::error::$stale"; exit 1; else echo "::warning::$stale"; fi
fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cd "$ROOT"
g++ -std=c++17 -O2 -w "tools/$REEL.cpp" engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o "$T/reel"
mkdir "$T/parts"; "$T/reel" "$T/parts" # three cores
python3 "tools/$REEL.py" "$T/parts" "$OUT" "$V"
