# see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
F="$(gnustep-config --objc-flags | sed 's/-Wimport//;s/-Wstrict-selector-match//') -DGNUSTEP -std=c++17 -fobjc-exceptions -w"
for f in ui/Panel.cpp ui/PlatformMac.mm tests/MacPanelTest.mm; do g++ -x objective-c++ $F -O1 -c $f -o /tmp/gs/$(basename $f).o 2>&1 | grep -E "error" | head -12; done
g++ /tmp/gs/*.o $(gnustep-config --gui-libs) -lpthread -o /tmp/gs/test 2>&1 | grep -E "error|undefined" | head -5
cd /tmp/gs; DISPLAY=:9 HOME=/root timeout 100 ./test m_ 2>&1 | tail -30; echo "exit ${PIPESTATUS[0]}"
