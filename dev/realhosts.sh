#!/bin/bash
# The VST3 (built by dev/vsttest.sh) in pluginval, Tracktion's tester that many plugin makers use, under Wine: bash dev/realhosts.sh [strictness 1-10] [first seed] [rounds]
# Two rounds run side by side and take about half a minute. The Wine home is the one of the VST3 test, so not at the same time as dev/vsttest.sh or dev/fltest.sh 0.
# pluginval is free under the GPL. It is fetched once into $HOSTS, by its hash, and is no part of the repository. 1.0.3 and not 1.0.4: the newer one draws its own window in a way that hangs under Wine.
cd "$(dirname "$0")/.." || exit 1; ROOT=$PWD level=${1:-10} first=${2:-1} rounds=${3:-2}; T=${HOSTS:-/tmp/realhosts}; home=/tmp/fl0; mkdir -p "$T/pluginval" "$T/out" "$T/dl"
if [ ! -e "$T/pluginval/pluginval.exe" ]; then
    [ -s "$T/dl/pluginval.zip" ] || curl -sSfL -o "$T/dl/pluginval.zip" https://github.com/Tracktion/pluginval/releases/download/v1.0.3/pluginval_Windows.zip || exit 1
    echo "4d83bde21aebaf4d52ec0ca6d9f0c7119ad4181288eb82da103fade31a8523ad  $T/dl/pluginval.zip" | sha256sum -c --quiet && unzip -qoj "$T/dl/pluginval.zip" pluginval.exe -d "$T/pluginval" || exit 1; fi
mkdir -p $home; [ -d $home/.wine ] || cp -a "$HOME/.wine" $home/
pgrep -f "Xvfb :90" >/dev/null || (Xvfb :90 -screen 0 1400x900x24 >/dev/null 2>&1 &); sleep 1
cp -r "${VST3:-/tmp/b/TapparSAW.vst3}" "$T/out/" || exit 1; plugin=$T/out/$(basename "${VST3:-TapparSAW.vst3}") # a copy: the next build doesn't change it meanwhile
win() { echo "Z:$(realpath -m "$1" | tr / '\\')"; }; bad=0
for from in $(seq "$first" 2 $((first + rounds - 1))); do
    for seed in $(seq "$from" $((from + 1 < first + rounds ? from + 1 : from))); do
        ( WTIME=280 WHOME=$home WDISPLAY=:90 bash "$ROOT/dev/w.sh" "$T/pluginval/pluginval.exe" --strictness-level "$level" --random-seed "$seed" --timeout-ms 120000 --verbose --validate "$(win "$plugin")" < /dev/null > "$T/out/pluginval$seed.txt" 2>&1; echo "ended with $?" >> "$T/out/pluginval$seed.txt" ) & done; wait; done
for seed in $(seq "$first" $((first + rounds - 1))); do log=$T/out/pluginval$seed.txt; sed -i 's/\r$//' "$log"
    echo "pluginval, level $level, seed $seed: $(grep -ac '^Completed tests in' "$log") groups of tests, $(tail -1 "$log")"; tail -1 "$log" | grep -q 'with 0' || { bad=1; grep -a '!!!\|FAIL' "$log" | head -20; }; done; exit $bad
