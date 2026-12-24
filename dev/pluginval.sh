#!/bin/bash
# The VST3 in pluginval, Tracktion's tester that many plugin makers use, on a real Windows or a real Mac: bash dev/pluginval.sh Windows|macOS <TapparSAW.vst3> [fetch, to fetch it and no more]
# For GitHub's machines (build.yml, "hosts"). Here it runs under Wine: dev/realhosts.sh. A crash that comes once in many runs: dev/pluginval.ps1. pluginval is free under the GPL, fetched by its hash and no part of the repository.
plugin=$(cd "$(dirname "$2")" && pwd)/$(basename "$2"); [ -e "$plugin" ] || { echo "no $2"; exit 1; }
case $1 in
    Windows) sum=4d83bde21aebaf4d52ec0ca6d9f0c7119ad4181288eb82da103fade31a8523ad run=./pluginval.exe; plugin=$(cygpath -w "$plugin");;
    macOS) sum=6bb4d0acc964e775af155ec984c1566dc989dad2a708f64c773706d7baec43af run=pluginval.app/Contents/MacOS/pluginval;;
    *) exit 2;;
esac
mkdir -p pluginval && cd pluginval || exit 1
curl -sSfL --retry 3 -o p.zip "https://github.com/Tracktion/pluginval/releases/download/v1.0.3/pluginval_$1.zip" || exit 1
[ "$( (sha256sum p.zip 2> /dev/null || shasum -a 256 p.zip) | cut -d' ' -f1)" = $sum ] && if [ "$1" = Windows ]; then "$SYSTEMROOT/System32/tar.exe" -xf p.zip; else unzip -qo p.zip; fi || { echo "that is not the pluginval we know"; exit 1; }
[ "$3" = fetch ] && exit 0
bad=0
for seed in 1 2; do
    $run --strictness-level 10 --random-seed $seed --timeout-ms 120000 --verbose --validate "$plugin" > log$seed.txt 2>&1; r=$?
    echo "pluginval on $1, level 10, seed $seed: $(grep -ac '^Completed tests in' log$seed.txt) groups of tests, ended with $r in $SECONDS s"
    [ $r = 0 ] || { bad=1; grep -a '!!!\|FAIL' log$seed.txt | head -20; tail -40 log$seed.txt; }
done
exit $bad
