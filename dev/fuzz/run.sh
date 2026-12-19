#!/bin/bash
# Damaged project data, preset files, preset text and audio files against the engine, under the address and undefined-behaviour
# sanitizers. From the repository root: bash dev/fuzz/run.sh   (about five minutes). Every line must end in "0 failed".
cd "$(dirname "$0")/../.." || exit; mkdir -p /tmp/fz
for t in State File Audio; do
  g++ -std=c++17 -O1 -g -w -I. -fsanitize=address,undefined -fno-sanitize-recover=undefined dev/fuzz/${t}Fuzz.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/fz/$t || exit 1
done
UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/State 1500 7 tests/state-*.bin | tail -3
UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/File 6000 | tail -3
UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz/Audio 20000 | tail -3
