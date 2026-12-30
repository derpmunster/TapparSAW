# see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD; mkdir -p /tmp/b; [ -e /tmp/b/validator.exe ] || bash dev/buildval.sh
bash dev/buildfl.sh; bash dev/buildvst.sh >/dev/null
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -Ithird_party/flsdk tests/FakeHost.cpp -Wl,--stack,1048576 -lgdi32 -luser32 -lole32 -lshell32 -ladvapi32 -o /tmp/b/FakeHost.exe 2>&1 | grep error
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O1 -DRELEASE=1 -DNDEBUG -w -Ithird_party/vst3sdk tests/Vst3Host.cpp -Wl,--stack,1048576 $(ls /tmp/val/*.o | grep -v samples_vst-hosting) -lole32 -lshell32 -luser32 -lgdi32 -o /tmp/b/Vst3Host.exe 2>&1 | grep -E "error|undefined" | head -5
pgrep -f "Xvfb :9 " >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1; rm -rf "$HOME/.wine/drive_c/users/$(whoami)/Documents/TapparSAW/Presets"; cd /tmp/b; bash "$ROOT"/dev/w.sh reg delete 'HKCU\Software\TapparSAW' /v Scale /f >/dev/null 2>&1 # at 100 %, whatever size a picture run left: the clicks go by places (1.25)
echo "-- FL"; bash "$ROOT"/dev/w.sh FakeHost.exe TapparSAW_x64.dll s_; echo "-- VST3"; bash "$ROOT"/dev/w.sh Vst3Host.exe TapparSAW.vst3; bash "$ROOT"/dev/w.sh validator.exe TapparSAW.vst3 | grep Result; for f in s_*.bmp; do convert $f ${f%.bmp}.png; done
