#!/bin/bash
# The demo reel and its timings, which every release carries next to the zips (the owner, 2026-12-22). GitHub's build makes them:
#   bash dev/reel.sh <folder>   ->  TapparSAW-<version>-Demo-reel.mp3 and TapparSAW-<version>-Demo-reel-timings.txt
# Every x.y version gets a reel of its own (dev/HANDOFF.md, "The demo reel"): write its two sources in tools/ and set the three names here.
# With RELEASE=true an old reel stops the build; otherwise it only warns. Needs g++, git, python3 with numpy, and ffmpeg.
set -euo pipefail
FOR=1.13         # the version this reel shows: 1.13.1 may use it too, 1.14 may not
REEL=reel_113    # tools/<this>.cpp renders the sections, tools/<this>.py puts them in order, levels them and writes the timings
BEFORE=1.12.0    # the published version that plays the "before" of each pair
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/^project(TapparSAW VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")
if [ "${V%.*}" != "$FOR" ]; then
    stale="TapparSAW $V still has the demo reel of $FOR. See dev/HANDOFF.md, \"The demo reel\""
    if [ "${RELEASE:-false}" = true ]; then echo "::error::$stale"; exit 1; else echo "::warning::$stale"; fi
fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir "$T/new" "$T/old" "$T/before"
cd "$ROOT"
git rev-parse -q --verify "refs/tags/v$BEFORE" > /dev/null || git fetch -q --depth 1 origin "refs/tags/v$BEFORE:refs/tags/v$BEFORE" # GitHub's checkout has no tags
git archive "v$BEFORE" engine third_party | tar -x -C "$T/before"; mkdir "$T/before/tools"; cp "tools/$REEL.cpp" "$T/before/tools/"
build() { (cd "$1" && g++ -std=c++17 -O2 -w "tools/$REEL.cpp" engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o "$2"); }
build "$ROOT" "$T/reel" & build "$T/before" "$T/reel-before" & wait %1; wait %2
"$T/reel" "$T/new" sounds; "$T/reel" "$T/new" styles; "$T/reel" "$T/new" pairs; "$T/reel-before" "$T/old" pairs # each uses three cores
python3 "tools/$REEL.py" "$T/new" "$T/old" "$OUT" "$V" "$BEFORE"
