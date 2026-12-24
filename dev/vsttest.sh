#!/bin/bash
# the VST3 in its stand-in host and in Steinberg's validator, in the Wine home of the FL test (/tmp/fl0, so not both at once): bash dev/vsttest.sh, or with "run" to test what is built already; see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD; home=/tmp/fl0
[ -e /tmp/b/validator.exe ] || bash dev/buildval.sh
[ "$1" = run ] || bash dev/buildvst.sh > /tmp/b/buildvst.txt 2>&1 || cat /tmp/b/buildvst.txt
rm -f /tmp/b/Vst3Host.exe # what does not compile must not run as it was before
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O1 -DRELEASE=1 -DNDEBUG -w -Ithird_party/vst3sdk tests/Vst3Host.cpp -Wl,--stack,1048576 $(ls /tmp/val/*.o | grep -v samples_vst-hosting) -lole32 -lshell32 -luser32 -lgdi32 -o /tmp/b/Vst3Host.exe 2>&1 | grep -E "error|undefined" | head -5
mkdir -p $home; [ -d $home/.wine ] || cp -a "$HOME/.wine" $home/
pgrep -f "Xvfb :90" >/dev/null || (Xvfb :90 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1; cd /tmp/b || exit
w() { WHOME=$home WDISPLAY=:90 bash "$ROOT"/dev/w.sh "$@" < /dev/null; }
WHOME=$home WDISPLAY=:90 bash "$ROOT"/dev/mark.sh Vst3Host.exe validator.exe; w reg delete 'HKCU\Software\TapparSAW' /v Scale /f >/dev/null 2>&1 # at 100 %, whatever size a picture run left
V=${VST3:-TapparSAW.vst3}; w Vst3Host.exe "$V" 2>&1 | grep -v ALSA; w validator.exe "$V" 2>&1 | grep -E "Result|[Ss]napshots? for"
