# Runs NiilBongo's FL stand-in host under Wine: bash niilbongo/dev-test.sh "0 1 2"  (skins; pictures in /tmp/b/nb<skin>_*.png)
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -Ithird_party/flsdk -I. niilbongo/tests/FakeHost.cpp -lgdi32 -luser32 -lole32 -lshell32 -ladvapi32 -o /tmp/b/NBHost.exe 2>&1 | grep error
pgrep Xvfb >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1; cd /tmp/b
for k in ${1:-0}; do echo "-- skin $k"; bash "$ROOT"/dev/w.sh NBHost.exe NiilBongo_x64.dll nb$k"_" $k; for f in nb${k}_*.bmp; do convert $f ${f%.bmp}.png; rm $f; done; done
