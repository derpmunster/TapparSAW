# see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD; mkdir -p /tmp/gs
for f in Imprints Bodies AudioFile; do [ /tmp/gs/$f.cpp.o -nt engine/$f.cpp ] || g++ -std=c++17 -O2 -w -I. -c engine/$f.cpp -o /tmp/gs/$f.cpp.o; done
pgrep -f "Xvfb :9 " >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &)
F="$(gnustep-config --objc-flags | sed 's/-Wimport//;s/-Wstrict-selector-match//') -DGNUSTEP -std=c++17 -fobjc-exceptions -w"
rm -f /tmp/gs/test /tmp/gs/Panel.cpp.o /tmp/gs/PlatformMac.mm.o /tmp/gs/MacPanelTest.mm.o # what does not compile must not run as it was before
for f in ui/Panel.cpp ui/PlatformMac.mm tests/MacPanelTest.mm; do g++ -x objective-c++ $F -O1 -c $f -o /tmp/gs/$(basename $f).o 2>&1 | grep -E "error" | head -12 & done; wait
g++ /tmp/gs/*.o $(gnustep-config --gui-libs) -lpthread -o /tmp/gs/test 2>&1 | grep -E "error|undefined" | head -5
cd /tmp/gs; DISPLAY=:9 HOME=/root timeout 100 ./test m_ > out.txt 2>&1; E=$?; tail -30 out.txt; echo "$(grep -c '^PASS' out.txt) passed, $(grep -c '^FAIL' out.txt) failed, exit $E"
