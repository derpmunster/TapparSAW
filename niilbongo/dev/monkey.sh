#!/bin/bash
# The fault hunt in the window and in the plugins: monkey.sh [steps] [first seed] [runs] [monkey | flmonkey | vstmonkey] [two]
# monkey.cpp clicks, drags, types, drops files and picks from menus at random; flmonkey.cpp does so too, around the whole plugin for FL with a pretend FL
# that never keeps still, and vstmonkey.cpp around the whole VST3 plugin with a pretend host ("two": in two threads). Four runs at a time, with the
# compiler's checks for memory and undefined behaviour. A run with a fault says so, with the last things it did, and can be played again by its seed.
cd "$(dirname "$0")/../.." || exit 1
steps=${1:-3000} first=${2:-1} runs=${3:-8} what=${4:-monkey} how=$5; out=${TMPDIR:-/tmp}/niilbongo-$what; rm -rf "$out/src"; mkdir -p "$out/src/niilbongo" "$out/sdk"
for d in engine third_party niilbongo/engine niilbongo/dev; do ln -s "$PWD/$d" "$out/src/$d"; done; cp -rL ui "$out/src/ui"; cp -rL niilbongo/ui niilbongo/fl niilbongo/vst3 "$out/src/niilbongo/"; cp niilbongo/dev/NoGdi.h "$out/src/ui/MacGdi.h"
S=$PWD/third_party/vst3sdk; flags="-std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -D_GLIBCXX_ASSERTIONS -DRELEASE=1 -DNB_NO_NET -DPRODUCT_NAME=\"NiilBongo\" -I$out/src -I$PWD/third_party/flsdk -I$S"
sdk=; if [ "$what" = vstmonkey ]; then # the parts of Steinberg's SDK that a VST3 plugin and a small host need, built once
    sdk=$(printf '%s ' base/source/{baseiids,fbuffer,fdebug,fobject,fstreamer,fstring,updatehandler,timer} base/thread/source/flock pluginterfaces/base/{conststringtable,coreiids,funknown,ustring} public.sdk/source/common/{commoniids,memorystream,pluginview} public.sdk/source/main/{moduleinit,pluginfactory} public.sdk/source/vst/{vstbus,vstcomponentbase,vstinitiids,vstparameters,vstsinglecomponenteffect} public.sdk/source/vst/hosting/{eventlist,parameterchanges})
    printf '%s\n' $sdk | xargs -P 4 -I{} sh -c 'o="$1/sdk/$(basename "{}").o"; [ "$o" -nt "$2/{}.cpp" ] || g++ $3 -c "$2/{}.cpp" -o "$o"' _ "$out" "$S" "$flags" || exit 1; fi
rm -f "$out/$what.o" "$out/DrumPanel.o"; (cd "$out/src" && for f in niilbongo/dev/$what niilbongo/ui/DrumPanel; do g++ $flags -c $f.cpp -o "$out/$(basename $f).o" & done; wait) && g++ -fsanitize=address,undefined "$out/$what.o" "$out/DrumPanel.o" $(for f in $sdk; do echo "$out/sdk/$(basename $f).o"; done) -lpthread -o "$out/$what" || exit 1
seq "$first" $((first + runs - 1)) | xargs -P 4 -I{} sh -c 'rm -rf "$0/home{}"; ASAN_OPTIONS=detect_leaks=1 "$0/$2" {} "$1" "$0/home{}" $3 > "$0/{}.txt" 2>&1; [ $? -gt 1 ] && echo "seed {}: CRASHED" >> "$0/{}.txt"; true' "$out" "$steps" "$what" "$how"
bad=0; for s in $(seq "$first" $((first + runs - 1))); do grep -hE "FAULT|ERROR|runtime error|Assertion|^seed" "$out/$s.txt" | cut -c1-200; grep -qE "FAULT|ERROR|runtime error|Assertion|CRASHED" "$out/$s.txt" && bad=1; done; exit $bad
