#!/bin/bash
# Damaged project data, preset files, preset text and audio files, sounds nobody would record in Morph and the wave editor, odd tempos, places and sample rates against the engine, under the address and undefined-behaviour
# sanitizers, the whole window under a random hand, Undo after everything that hand does, the width of every hint, and every control under everything a hand does to one. From the repository root: bash dev/fuzz/run.sh [seed]   (about six minutes on four cores, nearly all of them for the window).
# Every line must end in "0 failed".
cd "$(dirname "$0")/../.." || exit; O=/tmp/fz; T=$O/panel; mkdir -p $T/ui $T/home; S=${1:-7}
export UBSAN_OPTIONS=print_stacktrace=1; F="-std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=undefined"
# The window: ui/ as it is, but with drawing calls that need no screen (NullGdi.h).
ln -sfn "$PWD/engine" $T/engine; for f in Panel.cpp Panel.h Platform.h Controls.h Fonts.h FontData.h Hints.h Skins.h Wordmark.h; do ln -sf "$PWD/ui/$f" $T/ui/$f; done; ln -sf "$PWD/dev/fuzz/NullGdi.h" $T/ui/MacGdi.h
B=()
one() { g++ $F $3 -I. -c "$1" -o "$O/$2.o"; }
one $T/ui/Panel.cpp Panel "-I$T" & B+=($!); one dev/fuzz/PanelFuzz.cpp PanelFuzz "-I$T" & B+=($!); one dev/fuzz/StateFuzz.cpp StateFuzz & B+=($!); one dev/fuzz/UndoFuzz.cpp UndoFuzz "-I$T -Idev/fuzz" & B+=($!)
sed 's/^class PanelImpl/struct PanelImpl/; s/^private:/public:/' ui/Panel.cpp > $T/ui/Open.cpp; g++ -std=c++17 -w -I$T -I$T/ui -Idev/fuzz -I. -c dev/fuzz/Hints.cpp -o $O/Hints.o & B+=($!); g++ -std=c++17 -w -I$T -I$T/ui -Idev/fuzz -I. -c dev/fuzz/Habits.cpp -o $O/Habits.o & B+=($!)
{ for f in engine/AudioFile engine/Bodies engine/Imprints dev/fuzz/FileFuzz dev/fuzz/AudioFuzz; do one $f.cpp "$(basename $f)" || exit 1; done; } & B+=($!); one dev/fuzz/TimeFuzz.cpp TimeFuzz & B+=($!); one dev/fuzz/SoundFuzz.cpp SoundFuzz & B+=($!)
for b in "${B[@]}"; do wait "$b" || exit 1; done
E="$O/Imprints.o $O/Bodies.o $O/AudioFile.o -lpthread"; for t in State File Audio Time Sound; do g++ -fsanitize=address,undefined $O/${t}Fuzz.o $E -o $O/$t || exit 1; done; g++ -fsanitize=address,undefined $O/Panel.o $O/PanelFuzz.o $E -o $O/PanelRun || exit 1; g++ -fsanitize=address,undefined $O/UndoFuzz.o $E -o $O/UndoRun || exit 1; g++ -fsanitize=address,undefined $O/Hints.o $E -o $O/HintRun || exit 1; g++ -fsanitize=address,undefined $O/Habits.o $E -o $O/HabitRun || exit 1
( $O/State 3000 "$S" tests/state-*.bin 2>&1 | tail -3 ) & ( $O/State 3000 $((S + 1)) tests/state-*.bin 2>&1 | tail -3 ) & ( $O/File 6000 2>&1 | tail -3 ) & ( $O/Audio 20000 2>&1 | tail -3 ) & mkdir -p $T/home/hints $T/home/habits; ( HOME=$T/home/hints $O/HintRun 2>&1 | tail -3 ) & ( HOME=$T/home/habits $O/HabitRun 2>&1 | tail -9 ) & wait
for s in 1 2 3 4; do ( $O/Time 30 $((S * 10 + s)) 2>&1 | tail -3 ) & done; wait
for s in 1 2 3 4; do ( $O/Sound 60 $((S * 10 + s)) 2>&1 | tail -3 ) & done; wait
for s in 1 2 3; do mkdir -p $T/home/$s; HOME=$T/home/$s $O/PanelRun 12 $s 2>&1 | tail -3 & done; mkdir -p $T/home/undo; HOME=$T/home/undo $O/UndoRun 8 "$S" 1000 2>&1 | tail -3 & wait
