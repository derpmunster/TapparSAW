#!/bin/bash
# The code between a host and the synth under a careless host and the address and undefined-behaviour sanitizers, on Linux and without a screen: the VST3 (Vst3Fuzz.cpp) and the FL Studio version (FlFuzz.cpp).
#   bash dev/fuzz/hosts.sh [first seed] [sessions] [seconds each] [vst3 or fl, for one of them]      Two seeds of each side by side; a minute and a half to build.
# Every line must end in "0 failed". The window is the one of dev/fuzz/run.sh, made here when it is not there yet.
cd "$(dirname "$0")/../.." || exit; O=/tmp/fz T=/tmp/fz/panel S=third_party/vst3sdk; mkdir -p $T/ui $T/home $O/sdk; export UBSAN_OPTIONS=print_stacktrace=1 ASAN_OPTIONS=detect_leaks=1; first=${1:-1}; which=${4:-both}
ln -sfn "$PWD/engine" $T/engine; for f in Panel.cpp Panel.h Platform.h Controls.h Fonts.h FontData.h Hints.h Skins.h Wordmark.h; do ln -sf "$PWD/ui/$f" $T/ui/$f; done; ln -sf "$PWD/dev/fuzz/NullGdi.h" $T/ui/MacGdi.h
F="-std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=undefined"; B=()
new() { [ -e "$1" ] && [ -z "$(find engine ui vst3 fl dev/fuzz -newer "$1" -type f | head -1)" ]; } # built already, and nothing has changed since
sdk() { for f in "$@"; do o=$O/sdk/$(basename "$f").o; [ "$o" -nt "$S/$f.cpp" ] || g++ -std=c++17 -O1 -g -w -DRELEASE=1 -DNDEBUG -I$S -c "$S/$f.cpp" -o "$o" || exit 1; done; }
[ $which = fl ] || { sdk base/source/{baseiids,fbuffer,fdebug,fobject,fstreamer,fstring,timer,updatehandler} base/thread/source/flock pluginterfaces/base/{conststringtable,coreiids,funknown,ustring} public.sdk/source/common/{commoniids,pluginview} public.sdk/source/main/{pluginfactory,moduleinit,linuxmain} public.sdk/source/vst/{vstsinglecomponenteffect,vstcomponentbase,vstbus,vstinitiids,vstparameters} & B+=($!); }
[ $which = fl ] || { new $O/Vst3Fuzz.o || { rm -f $O/Vst3Fuzz.o; g++ $F -DRELEASE=1 -DNDEBUG -I$T -Idev/fuzz -I. -isystem $S -c dev/fuzz/Vst3Fuzz.cpp -o $O/Vst3Fuzz.o; } & B+=($!); }
[ $which = vst3 ] || { new $O/FlFuzz.o || { rm -f $O/FlFuzz.o; g++ $F -I$T -Idev/fuzz -I. -isystem third_party/flsdk -c dev/fuzz/FlFuzz.cpp -o $O/FlFuzz.o; } & B+=($!); }
new $O/Panel.o || g++ $F -I$T -I. -c $T/ui/Panel.cpp -o $O/Panel.o & B+=($!)
{ for f in AudioFile Bodies Imprints; do [ $O/$f.o -nt engine/$f.cpp ] && new $O/$f.o || g++ $F -I. -c engine/$f.cpp -o $O/$f.o || exit 1; done; } & B+=($!)
for b in "${B[@]}"; do wait "$b" || exit 1; done
E="$O/Panel.o $O/Imprints.o $O/Bodies.o $O/AudioFile.o -lpthread -ldl"
[ $which = fl ] || g++ -fsanitize=address,undefined $O/Vst3Fuzz.o $O/sdk/*.o $E -o $O/Vst3Run || exit 1
[ $which = vst3 ] || g++ -fsanitize=address,undefined $F -x c++ -isystem third_party/flsdk third_party/flsdk/fp_plugclass.cpp -x none $O/FlFuzz.o $E -o $O/FlRun || exit 1
[ $which = both ] && R="Vst3Run FlRun Vst3Run FlRun"; [ $which = vst3 ] && R="Vst3Run Vst3Run Vst3Run Vst3Run"; [ $which = fl ] && R="FlRun FlRun FlRun FlRun"; k=0
for r in $R; do s=$((first + k)); mkdir -p $T/home/host$k; HOME=$T/home/host$k timeout 300 $O/$r "${2:-4}" $s "${3:-6}" > $O/host_$k.txt 2>&1 & k=$((k + 1)); done; wait
for k in 0 1 2 3; do grep -aE -A5 "runtime error|ERROR|^FAIL|terminate" $O/host_$k.txt | head -9 | cut -c1-240; tail -1 $O/host_$k.txt | cut -c1-240; done # the whole of it is in /tmp/fz/host_*.txt
