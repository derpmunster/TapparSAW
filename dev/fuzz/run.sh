#!/bin/bash
# Damaged project data, preset files, preset text and audio files against the engine, under the address and undefined-behaviour
# sanitizers. From the repository root: bash dev/fuzz/run.sh   (about five minutes). Every line must end in "0 failed".
cd "$(dirname "$0")/../.." || exit; mkdir -p /tmp/fz
for t in State File Audio; do
  g++ -std=c++17 -O1 -g -w -I. -fsanitize=address,undefined -fno-sanitize-recover=undefined dev/fuzz/${t}Fuzz.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/fz/$t || exit 1
done
UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/State 1500 7 tests/state-*.bin | tail -3
UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/File 6000 | tail -3
UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/Audio 20000 | tail -3
# The window under random clicks, drags, menus, typing and dropped files: ui/ as it is, but with drawing calls that need no screen (NullGdi.h).
T=/tmp/fz/panel; mkdir -p $T/ui $T/home; ln -sfn "$PWD/engine" $T/engine; for f in Panel.cpp Panel.h Platform.h Controls.h Fonts.h FontData.h Hints.h Skins.h Wordmark.h; do ln -sf "$PWD/ui/$f" $T/ui/$f; done; ln -sf "$PWD/dev/fuzz/NullGdi.h" $T/ui/MacGdi.h
for f in $T/ui/Panel.cpp dev/fuzz/PanelFuzz.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp; do g++ -std=c++17 -O1 -g -w -I$T -I. -fsanitize=address,undefined -fno-sanitize-recover=undefined -c $f -o $T/$(basename $f).o & done; wait
g++ -fsanitize=address,undefined $T/*.o -lpthread -o /tmp/fz/Panel || exit 1
for s in 1 2 3; do mkdir -p $T/home/$s; HOME=$T/home/$s UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/Panel 12 $s | tail -3 & done; wait
