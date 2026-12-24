#!/bin/bash
# The finished VST3 in pluginval, Tracktion's tester that many plugin makers use, on a real Windows or a real Mac: pluginval.sh Windows|macOS <NiilBongo.vst3>
# For GitHub's machines (build.yml, hosts-windows and hosts-mac). It puts the plugin in and takes it out, opens and closes its window, turns every knob from several
# threads, changes sample rates and block sizes, saves and opens. pluginval is free under the GPL: fetched by its hash, and no part of the repository or of a release.
plugin=$(cd "$(dirname "$2")" && pwd)/$(basename "$2"); [ -e "$plugin" ] || { echo "no $2"; exit 1; }
case $1 in
    Windows) sum=4d83bde21aebaf4d52ec0ca6d9f0c7119ad4181288eb82da103fade31a8523ad run=./pluginval.exe plugin=$(cygpath -w "$plugin"); unpack() { 7z x -y "$1" > /dev/null; };; # Git's shell has no unzip
    macOS) sum=6bb4d0acc964e775af155ec984c1566dc989dad2a708f64c773706d7baec43af run=pluginval.app/Contents/MacOS/pluginval; unpack() { unzip -qo "$1"; };;
    *) echo "Windows or macOS?"; exit 2;;
esac
mkdir -p pluginval && cd pluginval || exit 1
curl -sSfL --retry 3 -o p.zip "https://github.com/Tracktion/pluginval/releases/download/v1.0.3/pluginval_$1.zip" || exit 1
[ "$( (sha256sum p.zip 2> /dev/null || shasum -a 256 p.zip) | cut -d' ' -f1)" = $sum ] || { echo "that is not the pluginval we know"; exit 1; }
unpack p.zip && [ -e $run ] || { echo "pluginval could not be unpacked"; exit 1; }
bad=0
for seed in 1 2 3; do
    from=$SECONDS; $run --strictness-level 10 --random-seed $seed --timeout-ms 120000 --verbose --validate "$plugin" > log$seed.txt 2>&1; r=$?; groups=$(grep -ac '^Completed tests in' log$seed.txt)
    echo "pluginval on $1, level 10, seed $seed: $groups groups of tests, ended with $r after $((SECONDS - from)) s"
    [ $r = 0 ] && [ "$groups" -gt 10 ] || { bad=1; grep -a '!!!\|FAIL' log$seed.txt | head -20; tail -40 log$seed.txt; }
done
exit $bad
