#!/bin/bash
# the window and FL test in one or more looks: fltest.sh "0 1 2" runs all three at once, each in a Wine home of its own under /tmp/fl<look>; see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
rm -f /tmp/b/FakeHost.exe # what does not compile must not run as it was before
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -Ithird_party/flsdk tests/FakeHost.cpp -Wl,--stack,1048576 -lgdi32 -luser32 -lole32 -lshell32 -ladvapi32 -o /tmp/b/FakeHost.exe 2>&1 | grep error
cd /tmp/b || exit
one() { # the test starts without the presets and the window size an earlier run saved
    local k=$1 home=/tmp/fl$1; mkdir -p "$home"; [ -d "$home/.wine" ] || cp -a "$HOME/.wine" "$home/"; rm -rf "$home/.wine/drive_c/users/$(whoami)/Documents/TapparSAW/Presets"
    pgrep -f "Xvfb :9$k" >/dev/null || (Xvfb ":9$k" -screen 0 1400x1200x24 >/dev/null 2>&1 &); sleep 1
    WHOME=$home WDISPLAY=":9$k" bash "$ROOT"/dev/mark.sh FakeHost.exe
    WHOME=$home WDISPLAY=":9$k" bash "$ROOT"/dev/w.sh reg delete 'HKCU\Software\TapparSAW' /v Scale /f >/dev/null 2>&1 # at 100 %, whatever size a picture run left
    WHOME=$home WDISPLAY=":9$k" bash "$ROOT"/dev/w.sh FakeHost.exe TapparSAW_x64.dll "n${k}_" "$k" > "/tmp/b/fl$k.txt" 2>&1; for f in n${k}_*.bmp; do convert "$f" "${f%.bmp}.png"; rm "$f"; done
}
for k in ${1:-0}; do one "$k" & done; wait
for k in ${1:-0}; do echo "-- skin $k"; cat "/tmp/b/fl$k.txt"; done
