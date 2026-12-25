#!/bin/bash
# Which code has no test ever run? Without arguments: builds the engine test and the four random runs (monkey, flmonkey, vstmonkey, soak) with clang's
# counters, lets them run (about four minutes) and says how much of each file ran. unrun.sh <part of a file's name> [least letters] [longest line]: every
# piece of that file which none of them reached, with its line. What stands there is dead, or a place where a fault can hide.
# Ubuntu keeps the counters in a package of their own: apt-get download libclang-rt-18-dev, dpkg -x <package> <folder>, RT=<folder>/.../libclang_rt.profile-x86_64.a
# Not counted: FakeHost, Vst3Host, the tests on Windows and on the Mac, habits.sh and paint.sh. The same seed plays another run here than with g++.
cd "$(dirname "$0")/../.." || exit 1
root=$PWD out=${TMPDIR:-/tmp}/niilbongo-unrun; if [ -n "$1" ]; then exec python3 niilbongo/dev/unrun.py "$@" "$out"/*.json; fi
RT=${RT:-$(ls "$(clang++ -print-resource-dir)"/lib/*/libclang_rt.profile*.a 2>/dev/null | head -1)}; [ -f "$RT" ] || { echo "clang's counters are missing, see the head of this script"; exit 1; }
rm -rf "$out"; mkdir -p "$out"/{sdk,raw,home} "$out/src/niilbongo"; for d in engine third_party niilbongo/{engine,dev,tests,tools}; do ln -s "$root/$d" "$out/src/$d"; done
cp -rL ui "$out/src/ui"; cp -rL niilbongo/{ui,fl,vst3} "$out/src/niilbongo/"; cp niilbongo/dev/NoGdi.h "$out/src/ui/MacGdi.h"
S=$root/third_party/vst3sdk; flags="-std=c++17 -O1 -w -DRELEASE=1 -DNB_NO_NET -DPRODUCT_NAME=\"NiilBongo\" -I$out/src -I$root/third_party/flsdk -I$S"
sdk=$(printf '%s ' base/source/{baseiids,fbuffer,fdebug,fobject,fstreamer,fstring,updatehandler,timer} base/thread/source/flock pluginterfaces/base/{conststringtable,coreiids,funknown,ustring} public.sdk/source/common/{commoniids,memorystream,pluginview} public.sdk/source/main/{moduleinit,pluginfactory} public.sdk/source/vst/{vstbus,vstcomponentbase,vstinitiids,vstparameters,vstsinglecomponenteffect} public.sdk/source/vst/hosting/{eventlist,parameterchanges})
printf '%s\n' $sdk | xargs -P 4 -I{} sh -c 'g++ $3 -c "$2/{}.cpp" -o "$1/sdk/$(basename "{}").o"' _ "$out" "$S" "$flags" || exit 1
(cd "$out/src" && printf '%s\n' niilbongo/dev/{monkey,flmonkey,vstmonkey,soak} niilbongo/ui/DrumPanel niilbongo/tests/EngineTest | xargs -P 4 -I{} sh -c 'clang++ $1 -fprofile-instr-generate -fcoverage-mapping -c {}.cpp -o "$2/$(basename {}).o"' _ "$flags" "$out") || exit 1
cd "$out" || exit 1; for p in monkey flmonkey vstmonkey soak EngineTest; do more=; case $p in *monkey) more=DrumPanel.o;; esac; [ $p = vstmonkey ] && more="$more $(echo sdk/*.o)"; g++ $p.o $more -u__llvm_profile_runtime "$RT" -lpthread -o $p || exit 1; done
{ echo EngineTest; for s in 1 2 3; do echo "monkey $s 6000 $out/home/m$s"; echo "flmonkey $s 4000 $out/home/f$s"; echo "vstmonkey $s 4000 $out/home/v$s"; echo "soak $s 3000"; done; echo "flmonkey 4 2000 $out/home/f4 two"; echo "vstmonkey 4 2000 $out/home/v4 two"; } |
    xargs -P 4 -L 1 sh -c 'cd "$0"; export LLVM_PROFILE_FILE="$1/raw/$2$3.profraw"; p=$2; shift 2; "'"$out"'/$p" "$@" > "'"$out"'/raw/$p$1.txt" 2>&1 || echo "$p $1 ended with a fault: raw/$p$1.txt"' "$root" "$out"
P=$(dirname "$(readlink -f "$(command -v clang++)")"); "$P/llvm-profdata" merge -sparse raw/*.profraw -o all.profdata || exit 1
for p in monkey flmonkey vstmonkey soak EngineTest; do "$P/llvm-cov" export ./$p -instr-profile=all.profdata -skip-expansions > $p.json & done; wait # one for each: a program that doesn't use a function says of it that it never ran
exec python3 "$root/niilbongo/dev/unrun.py" src/niilbongo/ 1000000 "$out"/*.json
