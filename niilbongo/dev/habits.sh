#!/bin/bash
# A hand on every knob, button and empty place of the window (habits.cpp): bash niilbongo/dev/habits.sh
cd "$(dirname "$0")/../.." || exit 1
out=${TMPDIR:-/tmp}/niilbongo-habits; rm -rf "$out"; mkdir -p "$out/src/niilbongo" "$out/home"
for d in engine third_party niilbongo/engine niilbongo/dev; do ln -s "$PWD/$d" "$out/src/$d"; done; cp -rL ui "$out/src/ui"; cp -rL niilbongo/ui "$out/src/niilbongo/"; cp niilbongo/dev/NoGdi.h "$out/src/ui/MacGdi.h"
sed -i 's/^private:/public:/; s/^class DrumPanelImpl/struct DrumPanelImpl/' "$out/src/niilbongo/ui/DrumPanel.cpp" # so that the test can ask it everything
cd "$out/src" && g++ -std=c++17 -O2 -w -DNB_NO_NET -DPRODUCT_NAME=\"NiilBongo\" -I. niilbongo/dev/habits.cpp -o "$out/habits" && cd "$out/home" && ../habits
