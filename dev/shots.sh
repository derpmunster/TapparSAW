# pictures of the window after a list of actions, see dev/pictures/Shots.cpp
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
cd /tmp/b; pgrep -f "Xvfb :9 " >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &); rm -f v_*.bmp; bash "$ROOT"/dev/w.sh Shots.exe TapparSAW_x64.dll v_ "$@"; for f in v_*.bmp; do convert $f ${f%.bmp}.png; rm $f; done
