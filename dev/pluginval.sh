#!/bin/bash
# The VST3 in pluginval, Tracktion's tester that many plugin makers use, on a real Windows or a real Mac: bash dev/pluginval.sh Windows|macOS <TapparSAW.vst3> [fetch, to fetch it and no more]
# For GitHub's machines (build.yml, "hosts"). Here it runs under Wine: dev/realhosts.sh. A crash that comes once in many runs: dev/pluginval.ps1. pluginval is free under the GPL, fetched by its hash and no part of the repository.
# 1.0.4, not 1.0.3 as under Wine: once in some hundred runs the older one crashes by itself while it goes through a plugin's knobs, whatever plugin it is. A lock of JUCE's, the library it is built with, was used after its end until May 2023:
# https://forum.juce.com/t/race-condition-i-e-crash-in-messagemanager-lock-with-fix/55870. It stopped one of our builds on 2026-12-24.
plugin=$(cd "$(dirname "$2")" && pwd)/$(basename "$2"); [ -e "$plugin" ] || { echo "no $2"; exit 1; }
case $1 in
    Windows) sum=c08e61ce3b96db41636f8ec7e76f4c7e2c13ebdac7fa1b5a1f52b4f32ec715ab run=./pluginval.exe; plugin=$(cygpath -w "$plugin");;
    macOS) sum=3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f run=pluginval.app/Contents/MacOS/pluginval;;
    *) exit 2;;
esac
mkdir -p pluginval && cd pluginval || exit 1
curl -sSfL --retry 3 -o p.zip "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_$1.zip" || exit 1
[ "$( (sha256sum p.zip 2> /dev/null || shasum -a 256 p.zip) | cut -d' ' -f1)" = $sum ] && if [ "$1" = Windows ]; then "$SYSTEMROOT/System32/tar.exe" -xf p.zip; else unzip -qo p.zip; fi || { echo "that is not the pluginval we know"; exit 1; }
[ "$3" = fetch ] && exit 0
bad=0
for seed in 1 2; do
    $run --strictness-level 10 --random-seed $seed --timeout-ms 120000 --verbose --validate "$plugin" > log$seed.txt 2>&1; r=$?
    echo "pluginval on $1, level 10, seed $seed: $(grep -ac '^Completed tests in' log$seed.txt) groups of tests, ended with $r in $SECONDS s"
    grep -a '^Time taken to open' log$seed.txt | sed 's/^/    /'
    [ $r = 0 ] || { bad=1; grep -a '!!!\|FAIL' log$seed.txt | head -20; tail -40 log$seed.txt; }
done
exit $bad
