#!/bin/bash
# NiilBongo's groove reel for the website (1.0.11, list updated each version), made by the release build next to the zips:
#   bash niilbongo/dev/reel.sh <folder>   ->  NiilBongo-<version>-Groove-reel.mp3 and NiilBongo-<version>-Groove-reel-timings.txt
# The grooves and what the timings say are in niilbongo/tools/reel/reel.txt. Needs g++, python3 with numpy, and ffmpeg.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$1"; OUT=$(cd "$1" && pwd)
V=$(sed -n 's/.*CFBundleShortVersionString<\/key><string>\([0-9.]*\)<.*/\1/p' "$ROOT/niilbongo/vst3/Info.plist.in")
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
(cd "$ROOT" && g++ -std=c++17 -O2 -w -I. niilbongo/tools/reel/groovereel.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o "$T/groovereel")
python3 "$ROOT/niilbongo/tools/reel/groovereel.py" "$T/groovereel" "$T" "$OUT" "$V"
