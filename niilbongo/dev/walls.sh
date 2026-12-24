#!/bin/bash
# NiilBongo's window and its FL Studio version on a real Mac with a careful memory, for what GNUstep can't tell: bash niilbongo/dev/walls.sh (build.yml, the look "mac-walls"). Both tests run
#   zombies   an object that is used after its end says so, and rubbish is written over all memory that is given back
#   walls     with a wall behind every piece of memory (Guard Malloc)
#   checked   built with the compiler's checks for memory and undefined behaviour
#   leaks     what nobody holds on to at the end, with the place that made it
cd "$(dirname "$0")/../.." || exit 1
tests="NBPanelTest NBMacHost"; checks="-g -fno-omit-frame-pointer -fsanitize=address,undefined"
build() { # <folder> <compiler's flags>
    cmake -S . -B "$1" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" -DCMAKE_CXX_FLAGS="$2" -DCMAKE_OBJCXX_FLAGS="$2" > "$1.txt" 2>&1 &&
    cmake --build "$1" --parallel 2 --target $tests nb_fl >> "$1.txt" 2>&1 || { echo "$1: not built"; grep -a "error" "$1.txt" | head -20; }
}
command_of() { command=("$1/niilbongo/$2"); [ "$2" = NBMacHost ] && command+=("$PWD/$1/out-niilbongo/FL Studio/NiilBongo/NiilBongo_x64.dylib") || command+=("$PWD/shot_"); }
run() { # <what> <build folder> <NAME=value>...
    local what=$1 b=$2; shift 2
    for t in $tests; do
        command_of "$b" $t; env "$@" "${command[@]}" > run.txt 2>&1; echo "== $what, $t: ended with $?, $(grep -ac PASS run.txt) PASS, $(grep -ac FAIL run.txt) FAIL"
        grep -a "FAIL\|deallocated instance\|runtime error\|malloc: \*\*\*\|SUMMARY" run.txt | sort | uniq -c | head -30; grep -a -A 24 "ERROR: AddressSanitizer" run.txt | head -60; tail -n 2 run.txt
    done
}
build plain "-g" & build checked "$checks" & wait
run zombies plain NSZombieEnabled=YES MallocScribble=1 MallocPreScribble=1
run walls plain DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib
run checked checked UBSAN_OPTIONS=print_stacktrace=1
for t in $tests; do command_of plain $t; MallocStackLogging=1 leaks --atExit -- "${command[@]}" > leaks.txt 2>&1; echo "== leaks, $t"; grep -a "leaks for\|ROOT LEAK" leaks.txt | head -40; grep -a "NiilBongo\|DrumPanel" leaks.txt | cut -c1-220 | sort | uniq -c | sort -rn | head -40; done
exit 0
