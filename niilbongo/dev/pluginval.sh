#!/bin/bash
# The finished VST3 in pluginval, Tracktion's tester that many plugin makers use, on a real Windows or a real Mac: pluginval.sh Windows|macOS <NiilBongo.vst3> [how many seeds, 3]
# For GitHub's machines (build.yml, hosts-windows and hosts-mac). It puts the plugin in and takes it out, opens and closes its window, turns every knob from several
# threads, changes sample rates and block sizes, saves and opens. pluginval is free under the GPL: fetched by its hash, and no part of the repository or of a release.
# 1.0.4, and not 1.0.3 as here under Wine: once in a hundred runs or so the older one crashes by itself while it goes through a plugin's knobs, by a lock of JUCE's that was used after its
# end until May 2023 (https://forum.juce.com/t/race-condition-i-e-crash-in-messagemanager-lock-with-fix/55870). It stopped one of TapparSAW's builds.
plugin=$(cd "$(dirname "$2")" && pwd)/$(basename "$2"); [ -e "$plugin" ] || { echo "no $2"; exit 1; }
case $1 in
    Windows) sum=c08e61ce3b96db41636f8ec7e76f4c7e2c13ebdac7fa1b5a1f52b4f32ec715ab run=./pluginval.exe plugin=$(cygpath -w "$plugin"); unpack() { 7z x -y "$1" > /dev/null; };; # Git's shell has no unzip
    macOS) sum=3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f run=pluginval.app/Contents/MacOS/pluginval; unpack() { unzip -qo "$1"; };;
    *) echo "Windows or macOS?"; exit 2;;
esac
mkdir -p pluginval && cd pluginval || exit 1
curl -sSfL --retry 3 -o p.zip "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_$1.zip" || exit 1
[ "$( (sha256sum p.zip 2> /dev/null || shasum -a 256 p.zip) | cut -d' ' -f1)" = $sum ] || { echo "that is not the pluginval we know"; exit 1; }
unpack p.zip && [ -e $run ] || { echo "pluginval could not be unpacked"; exit 1; }
bad=0
for seed in $(seq 1 "${3:-3}"); do
    from=$SECONDS; $run --strictness-level 10 --random-seed $seed --timeout-ms 120000 --verbose --validate "$plugin" > log$seed.txt 2>&1; r=$?; groups=$(grep -ac '^Completed tests in' log$seed.txt)
    echo "pluginval on $1, level 10, seed $seed: $groups groups of tests, ended with $r after $((SECONDS - from)) s"
    [ $r = 0 ] && [ "$groups" -gt 10 ] || { bad=1; grep -a '!!!\|FAIL' log$seed.txt | head -20; tail -40 log$seed.txt; }
done
exit $bad
