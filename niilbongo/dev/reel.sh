#!/bin/bash
# NiilBongo's groove reel and its timings, which every release carries next to the zips (the owner, 2026-12-22). GitHub's build makes them:
#   bash niilbongo/dev/reel.sh <folder>   ->  NiilBongo-<version>-Groove-reel.mp3 and NiilBongo-<version>-Groove-reel-timings.txt
# Every version gets a reel of its own: change the list in niilbongo/tools/reel/reel.txt (the grooves and what the timings say), then set FOR.
# With RELEASE=true a reel of an older version stops the build; otherwise it only warns. Needs g++, python3 with numpy, and ffmpeg.
set -euo pipefail
FOR=1.0.15 # the version this reel shows
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/.*CFBundleShortVersionString<\/key><string>\([0-9.]*\)<.*/\1/p' "$ROOT/niilbongo/vst3/Info.plist.in")
if [ "$V" != "$FOR" ]; then
    stale="NiilBongo $V still has the groove reel of $FOR. Give it a list of its own in niilbongo/tools/reel/reel.txt, then set FOR in niilbongo/dev/reel.sh"
    if [ "${RELEASE:-false}" = true ]; then echo "::error::$stale"; exit 1; else echo "::warning::$stale"; fi
fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
(cd "$ROOT" && g++ -std=c++17 -O2 -w -I. niilbongo/tools/reel/groovereel.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o "$T/groovereel")
python3 "$ROOT/niilbongo/tools/reel/groovereel.py" "$T/groovereel" "$T" "$OUT" "$V"
