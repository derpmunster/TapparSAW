# The standalone app under Wine: tests/PlayerTest natively, then tests/AppSmoke against the real exe and tests/AppTest with a pretend sound card. See dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD; mkdir -p /tmp/b
rm -f /tmp/b/PlayerTest /tmp/b/player.txt /tmp/b/AppSmoke.exe /tmp/b/AppTest.exe # what does not compile must not run as it was before
# the four builds side by side
(g++ -std=c++17 -O2 -w tests/PlayerTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/b/PlayerTest && /tmp/b/PlayerTest > /tmp/b/player.txt 2>&1) & player=$!
bash dev/buildapp.sh > /tmp/b/buildapp.txt 2>&1 & app=$!
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 tests/AppSmoke.cpp -luser32 -lgdi32 -ladvapi32 -o /tmp/b/AppSmoke.exe > /tmp/b/buildsmoke.txt 2>&1 & smoke=$!
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -Wl,--subsystem,console -Wl,--stack,1048576 tests/AppTest.cpp ui/Panel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lgdi32 -luser32 -lgdiplus -lole32 -lcomdlg32 -lshell32 -lwinmm -ladvapi32 -lavrt -ldwmapi -o /tmp/b/AppTest.exe > /tmp/b/buildtest.txt 2>&1 & test=$!
wait $player $app $smoke $test; grep -h -A3 -E "error|warning" /tmp/b/buildapp.txt /tmp/b/buildsmoke.txt /tmp/b/buildtest.txt | cut -c1-300 | head -40
grep -E "FAIL|^ " /tmp/b/player.txt; echo "-- player: $(grep -c PASS /tmp/b/player.txt) passed"
# Wine finds an audio output only if ALSA has one: a null device, which plays nothing at the right pace
[ -e "$HOME/.asoundrc" ] || echo 'pcm.!default { type null }' > "$HOME/.asoundrc"
pgrep -f "Xvfb :9 " >/dev/null || (Xvfb :9 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1
bash "$ROOT"/dev/mark.sh AppSmoke.exe AppTest.exe TapparSAW.exe
echo "-- app"; bash "$ROOT"/dev/w.sh AppSmoke.exe 2>&1 | grep -E "PASS|FAIL|^ "
echo "-- app, pretend sound card"; bash "$ROOT"/dev/w.sh AppTest.exe 2>&1 | grep -E "PASS|FAIL|^ "
