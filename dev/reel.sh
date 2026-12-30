#!/bin/bash
# The demo reel and its timings, which every release carries next to the zips (the owner, 2026-12-22). GitHub's build makes them:
#   bash dev/reel.sh <folder>   ->  TapparSAW-<version>-Demo-reel.mp3 and TapparSAW-<version>-Demo-reel-timings.txt
#   bash dev/reel.sh <folder> reel_116   the long one of 1.16's new sounds only, not part of the release
# The website plays the reel of the latest release, so it shows the whole synth: mostly synths, with a best of the guitars and pianos (the owner, 2026-12-23), modern sounds first: trance, house, and drum and bass (2026-12-29).
# Every x.y version gets a reel of its own (dev/HANDOFF.md, "The demo reel"): write its sources in tools/ and set the two names here.
# With RELEASE=true an old reel stops the build; otherwise it only warns. Needs g++, python3 with numpy and scipy, and ffmpeg.
set -euo pipefail
FOR=1.25         # the version this reel shows: 1.25.1 may use it too, 1.26 may not
REEL=${2:-site_125}    # site_<xy>: the list tools/site_<xy>.txt, played by tools/site.py. Another name: tools/<this>.py plays the sounds (or a .cpp of the same name does), puts them in order, levels them and writes the timings
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/^project(TapparSAW VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")
if [ "${V%.*}" != "$FOR" ]; then
    stale="TapparSAW $V still has the demo reel of $FOR. See dev/HANDOFF.md, \"The demo reel\""
    if [ "${RELEASE:-false}" = true ]; then echo "::error::$stale"; exit 1; else echo "::warning::$stale"; fi
fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cd "$ROOT"
mkdir "$T/parts"
if [ -f "tools/$REEL.cpp" ]; then g++ -std=c++17 -O2 -w "tools/$REEL.cpp" engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o "$T/reel"; "$T/reel" "$T/parts"; fi # three cores
case $REEL in site_*) python3 tools/site.py "$T/parts" "$OUT" "$V" "tools/$REEL.txt";; *) python3 "tools/$REEL.py" "$T/parts" "$OUT" "$V";; esac
