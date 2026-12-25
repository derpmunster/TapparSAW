#!/bin/bash
# The window and the FL Studio version on a real Mac with a careful memory, for what GNUstep can't tell: bash dev/walls.sh (build.yml, the look "mac-walls", 15 minutes). The tests of the window
# (tests/MacPanelTest.mm) and of the FL version (tests/MacHost.mm) run four times:
#   zombies   an object that is used after its end says so, and rubbish is written over all memory that is given back
#   walls     with a wall behind every piece of memory (Guard Malloc). All is many times slower there, so the tests wait longer (SAW_SLOW)
#   checked   built with the compiler's checks for memory and undefined behaviour
#   leaks     what nobody holds on to at the end, with the place that made it
cd "$(dirname "$0")/.." || exit 1
tests="PanelTest MacHost"; checks="-g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=vptr" # (vptr would need the insides of the plugin's classes in the test)
recipe() { cmake -S . -B "$1" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" -DCMAKE_CXX_FLAGS="$2" -DCMAKE_OBJCXX_FLAGS="$2" > "$1.txt" 2>&1 || { echo "$1: no recipe"; tail -n 20 "$1.txt"; }; } # <folder> <compiler's flags>
build() { cmake --build "$1" --parallel 2 --target $tests fl >> "$1.txt" 2>&1 || { echo "$1: not built"; grep -a -B 12 "error" "$1.txt" | head -60; }; }
command_of() { command=("$1/$2"); [ "$2" = MacHost ] && command+=("$PWD/$1/out/FL Studio/TapparSAW/TapparSAW_x64.dylib") || command+=("$PWD/shot_"); }
run() { # <what> <build folder> <NAME=value>...
    local what=$1 b=$2; shift 2
    for t in $tests; do
        command_of "$b" $t; local from=$SECONDS; env "$@" "${command[@]}" > run.txt 2>&1; echo "== $what, $t: ended with $? after $((SECONDS - from)) s, $(grep -ac ^PASS run.txt) PASS, $(grep -ac ^FAIL run.txt) FAIL"
        grep -a "^FAIL\|deallocated instance\|runtime error\|malloc: \*\*\*\|SUMMARY" run.txt | sort | uniq -c | head -30; grep -a -A 24 "ERROR: AddressSanitizer" run.txt | head -60; tail -n 2 run.txt
    done
}
recipe plain "-g"; recipe checked "$checks" # one after the other: both fetch the SDKs into the same folder
build plain & build checked & wait
run zombies plain NSZombieEnabled=YES MallocScribble=1 MallocPreScribble=1
run walls plain DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib SAW_SLOW=10
run checked checked UBSAN_OPTIONS=print_stacktrace=1 SAW_SLOW=3
for t in $tests; do command_of plain $t; MallocStackLogging=1 leaks --atExit -- "${command[@]}" > leaks.txt 2>&1; echo "== leaks, $t"; grep -a "leaks for" leaks.txt; sed '/^Binary Images/,$d' leaks.txt | grep -a -A 40 "^STACK OF" | cut -c1-200 | head -120; done
exit 0
