# Pictures of NiilBongo's window after a list of actions, see niilbongo/dev/Shots.cpp. Pictures land in /tmp/b/v_<name>.png
#   bash niilbongo/dev/shots.sh <skin>[,<size %>] commands...      e.g. bash niilbongo/dev/shots.sh 0 kit 13 shot afro
cd "$(dirname "$0")/../.." || exit; ROOT=$PWD
[ /tmp/b/NBShots.exe -nt niilbongo/dev/Shots.cpp ] && [ /tmp/b/NBShots.exe -nt niilbongo/tests/FakeHost.cpp ] || python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -Ithird_party/flsdk -I. niilbongo/dev/Shots.cpp -lgdi32 -luser32 -lole32 -lshell32 -ladvapi32 -o /tmp/b/NBShots.exe 2>&1 | grep error
cd /tmp/b; pgrep Xvfb >/dev/null || (Xvfb :9 -screen 0 2400x1600x24 >/dev/null 2>&1 &); sleep .5; rm -f v_*.bmp; bash "$ROOT"/dev/w.sh NBShots.exe NiilBongo_x64.dll v_ "$@"; for f in v_*.bmp; do [ -e "$f" ] && convert "$f" "${f%.bmp}.png" && rm "$f"; done
