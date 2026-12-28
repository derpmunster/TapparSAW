#!/bin/bash
# Does every player, tool and bench still fit the engine? Reads them all without building anything: 80 s on four cores.
#   bash dev/toolcheck.sh          run it when a function in engine/ gets another name: the tests don't use these, the demo reel does
# Two old benches stay as they were written, against the guitars of their time.
cd "$(dirname "$0")/.." || exit 1
OLD="dev/bench/noises_113.cpp dev/bench/replay.cpp"
one() { C="g++ -fsyntax-only"; grep -q "windows.h" "$1" && C="python3 -m ziglang c++ -target x86_64-windows-gnu -c -o /tmp/$(basename "$1").o"  # the reel's camera is a Windows program
    E=$($C -std=c++17 -w -I. "$1" 2>&1) && return; [[ " $OLD " == *" $1 "* ]] && { echo "old   $1"; return; }; echo "FAIL  $1: $(grep -m1 error <<< "$E" | cut -c1-200)"; return 1; }
export -f one; export OLD
ls tools/*.cpp dev/listening/*.cpp dev/bench/*.cpp | xargs -P "$(nproc)" -I{} bash -c 'one {}' && echo "every tool fits the engine"
