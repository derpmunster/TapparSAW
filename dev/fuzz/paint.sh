#!/bin/bash
# The Mac's window on GNUstep, drawn in parts as AppKit lets it, against a picture of it that is drawn whole (PaintFuzz.mm): the mouse over everything on every page, then random work with four seeds. About two minutes on four cores.
# From the repository root: bash dev/fuzz/paint.sh [first seed] [sessions] [events in a session]   Every line must end in "0 failed". Pictures of what it finds go to /tmp/gs/paint/<part>/.
cd "$(dirname "$0")/../.." || exit; O=/tmp/gs/paint; mkdir -p $O; S=${1:-1}
for f in Imprints Bodies AudioFile; do [ /tmp/gs/$f.cpp.o -nt engine/$f.cpp ] || g++ -std=c++17 -O2 -w -I. -c engine/$f.cpp -o /tmp/gs/$f.cpp.o & done; wait
pgrep -f "Xvfb :92 " > /dev/null || (Xvfb :92 -screen 0 1400x900x24 > /dev/null 2>&1 &); sleep 1 # a screen of its own: the app's test on :9 saw windows that were not its own; and no child of this script, which waits for its children
F="$(gnustep-config --objc-flags | sed 's/-Wimport//;s/-Wstrict-selector-match//') -DGNUSTEP -std=c++17 -fobjc-exceptions -w"; rm -f $O/PaintFuzz $O/*.o
for f in ui/Panel.cpp ui/PlatformMac.mm dev/fuzz/PaintFuzz.mm; do g++ -x objective-c++ $F -O1 -c $f -o $O/$(basename $f).o 2>&1 | grep error | head -5 & done; wait
g++ $O/*.o /tmp/gs/Imprints.cpp.o /tmp/gs/Bodies.cpp.o /tmp/gs/AudioFile.cpp.o $(gnustep-config --gui-libs) -lpthread -o $O/PaintFuzz || exit 1
run() { mkdir -p $O/$1/home/.fonts; cp ui/fonts/*.ttf $O/$1/home/.fonts/; ( cd $O/$1 && DISPLAY=:92 HOME=$PWD/home timeout -s KILL 280 ../PaintFuzz "${@:2}" -GSFontAntiAlias NO > out.txt 2> errors.txt; E=$?; grep FAIL out.txt | head -8; echo "$1: $(tail -1 out.txt | cut -c1-120)$([ $E -gt 1 ] && echo ", stopped with $E")" ); } # with a HOME of its own, and the window's own font in it
for k in 0 1 2 3; do run pages$k pages $k 4 & done; wait
for k in 0 1 2 3; do run seed$((S + k)) $((S + k)) ${2:-1} ${3:-4000} & done; wait
