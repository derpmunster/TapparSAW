#!/bin/bash
# The FL Studio version for the Mac, played by the pretend FL of tests/MacHost.mm: bash dev/machost.sh [folder for pictures/]        (40 s with building)
# Here with GNUstep in place of Apple's AppKit, as dev/mactest.sh. GitHub's Mac runs the same test on the real thing with every push, and dev/walls.sh with walls behind the memory.
cd "$(dirname "$0")/.." || exit; ROOT=$PWD; O=/tmp/gs/host; mkdir -p $O; [ -z "$1" ] || mkdir -p "$1"
pgrep -f "Xvfb :9 " >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &)
F="$(gnustep-config --objc-flags | sed 's/-Wimport//;s/-Wstrict-selector-match//') -DGNUSTEP -std=c++17 -fobjc-exceptions -w -fPIC -I third_party/flsdk ${SAW_FLAGS:-}"
rm -f $O/fl.so $O/test $O/[A-Zf]*.o # what does not compile must not run as it was before
for f in engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp ui/Panel.cpp ui/PlatformMac.mm fl/TapparSAW_FL.cpp third_party/flsdk/fp_plugclass.cpp tests/MacHost.mm; do
    case $f in ui/*|*.mm) X="-x objective-c++";; *) X=;; esac; g++ $X $F -O1 -c $f -o $O/$(basename $f).o 2>&1 | grep -E "error" | head -12 & done; wait
g++ -shared $(ls $O/*.o | grep -v MacHost) $(gnustep-config --gui-libs) ${SAW_FLAGS:-} -lpthread -o $O/fl.so 2>&1 | grep -E "error|undefined" | head -5
g++ $O/MacHost.mm.o $(gnustep-config --gui-libs) ${SAW_FLAGS:-} -ldl -lpthread -o $O/test 2>&1 | grep -E "error|undefined" | head -5
DISPLAY=:9 HOME=${HOME:-/root} timeout ${LIMIT:-130} $O/test $O/fl.so $1 > $O/out.txt 2>&1; E=$?; grep -v ALSA $O/out.txt | tail -60; echo "$(grep -c '^PASS' $O/out.txt) passed, $(grep -c '^FAIL' $O/out.txt) failed, exit $E"
