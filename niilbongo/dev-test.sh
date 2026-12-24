# Runs NiilBongo's FL stand-in host under Wine: bash niilbongo/dev-test.sh "0 1 2"  (skins; pictures in /tmp/b/nb<skin>_*.png)
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -Ithird_party/flsdk -I. niilbongo/tests/FakeHost.cpp -lgdi32 -luser32 -lole32 -lshell32 -ladvapi32 -o /tmp/b/NBHost.exe 2>&1 | grep error
pgrep Xvfb >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1; cd /tmp/b
for k in ${1:-0}; do echo "-- skin $k"; bash "$ROOT"/dev/w.sh NBHost.exe NiilBongo_x64.dll nb$k"_" $k; for f in nb${k}_*.bmp; do convert $f ${f%.bmp}.png; rm $f; done; done
# the rest, when asked: bash niilbongo/dev-test.sh "0" all   (engine natively and under Wine, VST3 host and validator, the app, the Mac window through GNUstep)
[ "$2" = all ] || exit 0
cd "$ROOT"; g++ -std=c++17 -O2 -w niilbongo/tests/EngineTest.cpp -lpthread -o /tmp/b/nbet && echo "-- engine: $(/tmp/b/nbet | grep -c PASS) passed, $(/tmp/b/nbet | grep -c FAIL) failed"
g++ -std=c++17 -O2 -w niilbongo/tests/StickerTest.cpp -o /tmp/b/nbst && echo "-- stickers: $(/tmp/b/nbst | tail -1)"
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -D_USE_MATH_DEFINES niilbongo/tests/EngineTest.cpp -o /tmp/b/NBEngineTest.exe 2>&1 | grep error
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O1 -DRELEASE=1 -DNDEBUG -w -Ithird_party/vst3sdk -I. niilbongo/tests/Vst3Host.cpp $(ls /tmp/val/*.o | grep -v samples_vst-hosting) -lole32 -lshell32 -luser32 -lgdi32 -ladvapi32 -o /tmp/b/NBVst3Host.exe 2>&1 | grep -E "error|undefined" | head -5
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w niilbongo/tests/AppSmoke.cpp -luser32 -lgdi32 -ladvapi32 -o /tmp/b/NBAppSmoke.exe 2>&1 | grep -A3 error
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -DPRODUCT_NAME=\"NiilBongo\" niilbongo/tests/AppDevices.cpp niilbongo/ui/DrumPanel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lgdi32 -luser32 -lgdiplus -lole32 -lcomdlg32 -lshell32 -lwinmm -ladvapi32 -luuid -lavrt -ldwmapi -o /tmp/b/NBAppDevices.exe 2>&1 | grep -A3 error
[ -e "$HOME/.asoundrc" ] || echo 'pcm.!default { type null }' > "$HOME/.asoundrc"
cd /tmp/b; echo "-- engine under Wine"; bash "$ROOT"/dev/w.sh NBEngineTest.exe 2>&1 | grep -E "FAIL|failed"; echo "-- VST3"; bash "$ROOT"/dev/w.sh NBVst3Host.exe NiilBongo.vst3 2>&1 | grep -E "FAIL|failed"; bash "$ROOT"/dev/w.sh validator.exe NiilBongo.vst3 | grep Result
echo "-- app"; bash "$ROOT"/dev/w.sh NBAppSmoke.exe 2>&1 | grep -E "FAIL|failed"; bash "$ROOT"/dev/w.sh NBAppDevices.exe 2>&1 | grep -E "FAIL|failed"
echo "-- what the window opens beside itself"; cd "$ROOT"; python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O1 -w -DPRODUCT_NAME=\"NiilBongo\" -D_USE_MATH_DEFINES -I. niilbongo/tests/WinPanelTest.cpp niilbongo/ui/DrumPanel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lgdi32 -luser32 -lgdiplus -lole32 -loleaut32 -lcomdlg32 -lshell32 -lwinmm -ladvapi32 -luuid -o /tmp/b/NBWinPanelTest.exe 2>&1 | grep -A3 error
bash "$ROOT"/dev/w.sh NBWinPanelTest.exe 2>&1 | grep -E "FAIL|failed"
cd "$ROOT"; mkdir -p /tmp/gs /tmp/gsn; for f in Imprints Bodies AudioFile; do [ /tmp/gs/$f.cpp.o -nt engine/$f.cpp ] || g++ -std=c++17 -O2 -w -I. -c engine/$f.cpp -o /tmp/gs/$f.cpp.o; done
F="$(gnustep-config --objc-flags | sed 's/-Wimport//;s/-Wstrict-selector-match//') -DGNUSTEP -std=c++17 -fobjc-exceptions -w -DPRODUCT_NAME=\"NiilBongo\" -DTAPPARSAW_VIEW=NiilBongoView_test -I."
for f in niilbongo/ui/DrumPanel.cpp ui/PlatformMac.mm niilbongo/tests/MacPanelTest.mm; do g++ -x objective-c++ $F -O1 -c $f -o /tmp/gsn/$(basename $f).o 2>&1 | grep -E "error" | head -12; done
g++ /tmp/gsn/*.o /tmp/gs/Imprints.cpp.o /tmp/gs/Bodies.cpp.o /tmp/gs/AudioFile.cpp.o $(gnustep-config --gui-libs) -lpthread -o /tmp/gsn/test 2>&1 | grep -E "error|undefined" | head -5
echo "-- Mac window"; cd /tmp/gsn; DISPLAY=:9 HOME=/root timeout 120 ./test m_ 2>&1 | grep -E "FAIL|failed"
