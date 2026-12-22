# The standalone app under Wine: tests/PlayerTest natively, then tests/AppSmoke against the real exe. See dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD; mkdir -p /tmp/b
g++ -std=c++17 -O2 -w tests/PlayerTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/b/PlayerTest && /tmp/b/PlayerTest | grep -E "FAIL|^ " ; echo "-- player: $(/tmp/b/PlayerTest | grep -c PASS) passed"
bash dev/buildapp.sh
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 tests/AppSmoke.cpp -luser32 -lgdi32 -ladvapi32 -o /tmp/b/AppSmoke.exe 2>&1 | grep -A3 error
# Wine finds an audio output only if ALSA has one: a null device, which plays nothing at the right pace
[ -e "$HOME/.asoundrc" ] || echo 'pcm.!default { type null }' > "$HOME/.asoundrc"
pgrep -f "Xvfb :9 " >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1
echo "-- app"; bash "$ROOT"/dev/w.sh AppSmoke.exe 2>&1 | grep -E "PASS|FAIL|^ "
