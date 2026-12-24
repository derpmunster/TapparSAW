#!/bin/bash
# NiilBongo's VST3 (from dev-build.sh vst) in two real hosts, under Wine and without a sound card: Carla's engine (carla.cpp) with three block sizes,
# and pluginval, Tracktion's tester, which many plugin makers use. realhosts.sh [strictness 1-10] [first seed] [rounds]    about a minute, a round 25 s more
# Both are free programs under the GPL. They are fetched once into $HOSTS and are no part of the repository. Needs Wine, zig and a display (DISPLAY=:9).
# pluginval 1.0.3, not 1.0.4: the newer one draws its own window in a way that hangs under Wine. Carla has a second VST3 part of its own, off by default
# and not finished: OWN=1 runs it. There notes and programs are missing and the knobs are one apart, so only a crash counts.
cd "$(dirname "$0")/../.." || exit 1; level=${1:-10} first=${2:-1} rounds=${3:-2}; T=${HOSTS:-/tmp/realhosts}; B=${B:-/tmp/b}; mkdir -p "$T/carla/inc" "$T/pluginval" "$T/out"
get() { [ -s "$2" ] || { curl -sSfL -o "$2.part" "$1" && echo "$3  $2.part" | sha256sum -c --quiet && mv "$2.part" "$2"; }; } # url, file, its sha256
if [ ! -e "$T/carla/libcarla_standalone2.dll" ]; then get https://github.com/falkTX/Carla/releases/download/v2.5.10/Carla-2.5.10-win64.zip "$T/carla.zip" 56264cd860b3e6e7b29221fb1e46d7d8a288fb001500f830bcd739ec7b115650 || exit 1
    unzip -qoj "$T/carla.zip" 'Carla-2.5.10-win64/Carla/libcarla_standalone2.dll' -d "$T/carla" && rm "$T/carla.zip" || exit 1; fi
if [ ! -e "$T/pluginval/pluginval.exe" ]; then get https://github.com/Tracktion/pluginval/releases/download/v1.0.3/pluginval_Windows.zip "$T/pluginval.zip" 4d83bde21aebaf4d52ec0ca6d9f0c7119ad4181288eb82da103fade31a8523ad || exit 1
    unzip -qoj "$T/pluginval.zip" pluginval.exe -d "$T/pluginval" && rm "$T/pluginval.zip" || exit 1; fi
head=https://raw.githubusercontent.com/falkTX/Carla/v2.5.10/source
get $head/backend/CarlaHost.h "$T/carla/inc/CarlaHost.h" 1789a2a56eb4664dee092de98229297eef8f465f82209aeec54f2e85e635bff2 && get $head/backend/CarlaBackend.h "$T/carla/inc/CarlaBackend.h" 0092e48f709397af804754c0f48b92c02930a96d1bbaa770b7f93dcdfd46c037 &&
get $head/includes/CarlaDefines.h "$T/carla/inc/CarlaDefines.h" 79680237f3b7b0305aa99f801af080c887a95e6228353fcc76cb644fc33ff817 && get $head/includes/CarlaNative.h "$T/carla/inc/CarlaNative.h" c1b1a806a95ee2e4935eec9699c233e6a3ee27fcc8da37002bb0034c9d81854f || exit 1
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O1 -w -I"$T/carla/inc" niilbongo/dev/carla.cpp -luser32 -o "$T/carla.exe" || exit 1
win() { echo "Z:$(realpath -m "$1" | tr / '\\')"; }; run() { local t=$1; shift; env -i PATH=/usr/bin:/bin HOME="$HOME" LANG=C.UTF-8 LC_ALL=C.UTF-8 DISPLAY="${DISPLAY:-:9}" WINEDEBUG=-all ${OWN:+CARLA_DO_NOT_USE_JUCE_FOR_VST3=1} timeout $t wine "$@"; }; bad=0; cp -r "$B/NiilBongo.vst3" "$T/out/" || exit 1; plugin=$T/out/NiilBongo.vst3 # a copy: the next build doesn't change it meanwhile
for block in 512 64 4096; do log=$T/out/carla$block.txt; run 120 "$T/carla.exe" "$(win "$T/carla")" "$(win "$plugin/Contents/x86_64-win/NiilBongo.vst3")" $block "$(win "$T/out/state$block.carxs")" > "$log" 2>&1; r=$?
    sed -i 's/\r$//' "$log"
    echo "Carla, blocks of $block: $(grep -ac '^PASS' "$log") passed, $(grep -a ' failed$' "$log" || echo "ended with $r")"; [ $r = 0 ] || { bad=1; grep -aA9 '^FAIL' "$log" | head -40; }; done
for seed in $(seq $first $((first + rounds - 1))); do log=$T/out/pluginval$seed.txt; (cd "$T/out" && run 280 "$T/pluginval/pluginval.exe" --strictness-level $level --random-seed $seed --timeout-ms 120000 --verbose --validate "$(win "$plugin")") > "$log" 2>&1; r=$?
    sed -i 's/\r$//' "$log"
    echo "pluginval, level $level, seed $seed: $(grep -ac '^Completed tests in' "$log") groups of tests, ended with $r"; [ $r = 0 ] || { bad=1; grep -a '!!!\|FAIL' "$log" | head -20; }; done; exit $bad
