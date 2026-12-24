#!/bin/bash
# The window, the audio thread and the synth's helpers side by side under the thread sanitizer: does any of them write where another one reads? The same random hand as in
# run.sh, with notes held while waves are drawn, presets change and several cores play. From the repository root: bash dev/fuzz/threads.sh [seed]   (under two minutes on four cores).
# Every line must begin with "0 warnings" and end in "0 failed". What it found stands in /tmp/fz/threads/<seed>.txt.
cd "$(dirname "$0")/../.." || exit; O=/tmp/fz/threads; T=$O/panel; mkdir -p $T/ui $T/home; S=${1:-7}; F="-std=c++17 -O1 -g -w -fsanitize=thread"
ln -sfn "$PWD/engine" $T/engine; for f in Panel.cpp Panel.h Platform.h Controls.h Fonts.h FontData.h Hints.h Skins.h Wordmark.h; do ln -sf "$PWD/ui/$f" $T/ui/$f; done; ln -sf "$PWD/dev/fuzz/NullGdi.h" $T/ui/MacGdi.h
B=()
one() { g++ $F $3 -I. -c "$1" -o "$O/$2.o"; }
one $T/ui/Panel.cpp Panel "-I$T" & B+=($!); one dev/fuzz/PanelFuzz.cpp PanelFuzz "-I$T" & B+=($!)
for f in AudioFile Bodies Imprints; do one engine/$f.cpp $f & B+=($!); done
for b in "${B[@]}"; do wait "$b" || exit 1; done
g++ -fsanitize=thread $O/Panel.o $O/PanelFuzz.o $O/Imprints.o $O/Bodies.o $O/AudioFile.o -lpthread -o $O/run || exit 1
for i in 1 2 3 4; do ( s=$((S * 10 + i)); mkdir -p $T/home/$s; HOME=$T/home/$s TSAN_OPTIONS="halt_on_error=0 history_size=4" $O/run 1 $s 3000 > $O/$s.txt 2>&1; echo "$(grep -c "WARNING: ThreadSanitizer" $O/$s.txt) warnings, $(tail -1 $O/$s.txt)" ) & done; wait
