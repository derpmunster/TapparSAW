#!/bin/bash
# The VST3 (built by dev/vsttest.sh) in two real hosts, under Wine and without a sound card: Carla's engine (dev/carla.cpp) with three block sizes, and pluginval, Tracktion's tester that many
# plugin makers use: bash dev/realhosts.sh [strictness 1-10] [first seed] [rounds]. All of it side by side in about 40 s. The Wine home is the one of the VST3 test, so not at the same time as dev/vsttest.sh or dev/fltest.sh 0.
# Both are free programs under the GPL. They are fetched once into $HOSTS, by their hashes, and are no part of the repository. pluginval 1.0.3 and not 1.0.4: the newer one draws its own window in a way that hangs under Wine. Once in some hundred runs it crashes by itself (dev/pluginval.sh says why).
cd "$(dirname "$0")/.." || exit 1; ROOT=$PWD level=${1:-10} first=${2:-1} rounds=${3:-2}; T=${HOSTS:-/tmp/realhosts}; home=/tmp/fl0; mkdir -p "$T/pluginval" "$T/carla/inc" "$T/out" "$T/dl"
get() { [ -s "$2" ] || { curl -sSfL -o "$2.part" "$1" && echo "$3  $2.part" | sha256sum -c --quiet && mv "$2.part" "$2"; }; } # address, file, its sha256
if [ ! -e "$T/pluginval/pluginval.exe" ]; then get https://github.com/Tracktion/pluginval/releases/download/v1.0.3/pluginval_Windows.zip "$T/dl/pluginval.zip" 4d83bde21aebaf4d52ec0ca6d9f0c7119ad4181288eb82da103fade31a8523ad || exit 1
    unzip -qoj "$T/dl/pluginval.zip" pluginval.exe -d "$T/pluginval" || exit 1; fi
if [ ! -e "$T/carla/libcarla_standalone2.dll" ]; then get https://github.com/falkTX/Carla/releases/download/v2.5.10/Carla-2.5.10-win64.zip "$T/dl/carla.zip" 56264cd860b3e6e7b29221fb1e46d7d8a288fb001500f830bcd739ec7b115650 || exit 1
    unzip -qoj "$T/dl/carla.zip" 'Carla-2.5.10-win64/Carla/libcarla_standalone2.dll' -d "$T/carla" && rm "$T/dl/carla.zip" || exit 1; fi # 240 MB for one file of it
S=https://raw.githubusercontent.com/falkTX/Carla/v2.5.10/source; I=$T/carla/inc
get $S/backend/CarlaHost.h "$I/CarlaHost.h" 1789a2a56eb4664dee092de98229297eef8f465f82209aeec54f2e85e635bff2 && get $S/backend/CarlaBackend.h "$I/CarlaBackend.h" 0092e48f709397af804754c0f48b92c02930a96d1bbaa770b7f93dcdfd46c037 &&
get $S/includes/CarlaDefines.h "$I/CarlaDefines.h" 79680237f3b7b0305aa99f801af080c887a95e6228353fcc76cb644fc33ff817 && get $S/includes/CarlaNative.h "$I/CarlaNative.h" c1b1a806a95ee2e4935eec9699c233e6a3ee27fcc8da37002bb0034c9d81854f || exit 1
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O1 -w -I"$I" dev/carla.cpp -Wl,--stack,1048576 -luser32 -o "$T/carla.exe" || exit 1
mkdir -p $home; [ -d $home/.wine ] || cp -a "$HOME/.wine" $home/
pgrep -f "Xvfb :90" >/dev/null || (Xvfb :90 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1
name=$(basename "${VST3:-TapparSAW.vst3}"); cp -r "${VST3:-/tmp/b/TapparSAW.vst3}" "$T/out/" || exit 1; plugin=$T/out/$name # a copy: the next build doesn't change it meanwhile
win() { echo "Z:$(realpath -m "$1" | tr / '\\')"; }; bad=0
run() { local log=$T/out/$1.txt; shift; WTIME=280 WHOME=$home WDISPLAY=:90 bash "$ROOT/dev/w.sh" "$@" < /dev/null > "$log" 2>&1; echo "ended with $?" >> "$log"; sed -i 's/\r$//' "$log"; }
WHOME=$home WDISPLAY=:90 bash dev/mark.sh carla.exe pluginval.exe; WHOME=$home WDISPLAY=:90 bash dev/w.sh reg delete 'HKCU\Software\TapparSAW' /v Scale /f > /dev/null 2>&1 < /dev/null # at 100 %, whatever size a picture run left
for block in 64 512 4096; do run carla$block "$T/carla.exe" "$(win "$T/carla")" "$(win "$plugin/Contents/x86_64-win/TapparSAW.vst3")" $block "$(win "$T/out/state$block.carxs")" & done
for from in $(seq "$first" 2 $((first + rounds - 1))); do P=()
    for seed in $(seq "$from" $((from + 1 < first + rounds ? from + 1 : from))); do run pluginval$seed "$T/pluginval/pluginval.exe" --strictness-level "$level" --random-seed "$seed" --timeout-ms 120000 --verbose --validate "$(win "$plugin")" & P+=($!); done; wait "${P[@]}"; done; wait
for block in 64 512 4096; do log=$T/out/carla$block.txt; echo "Carla, blocks of $block: $(grep -ac '^PASS' "$log") passed, $(grep -a ' failed$' "$log"), $(tail -1 "$log")"; tail -1 "$log" | grep -q 'with 0' || { bad=1; grep -aB6 -A9 '^FAIL' "$log" | grep -v ALSA | head -40; }; done
for seed in $(seq "$first" $((first + rounds - 1))); do log=$T/out/pluginval$seed.txt
    echo "pluginval, level $level, seed $seed: $(grep -ac '^Completed tests in' "$log") groups of tests, $(tail -1 "$log")"; tail -1 "$log" | grep -q 'with 0' || { bad=1; grep -a '!!!\|FAIL' "$log" | head -20; }; done; exit $bad
