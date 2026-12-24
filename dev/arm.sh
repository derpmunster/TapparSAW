#!/bin/bash
# Does a Mac with Apple's own processor play what Intel plays? bash dev/arm.sh [every how manyth preset]        (every 8th: a minute and a half with building, all 1,344: five minutes)
# Builds dev/bench/same117.cpp for both processors, plays the presets here and on an ARM processor that qemu imitates, and compares every bit: so the NEON half of engine/Simd.h is tested before
# GitHub's Mac sees it. Both round after every step here (-ffp-contract=off). Apple's compiler joins a times b plus c into one step that rounds once, so on a real Mac the last digit is another.
# Once: apt-get download qemu-user-static, and unpack its usr/bin/qemu-aarch64-static into /tmp/qemu.
cd "$(dirname "$0")/.." || exit; Q=${QEMU:-/tmp/qemu/qemu-aarch64-static}; [ -x "$Q" ] || { echo "no $Q, see the top of dev/arm.sh"; exit 1; }
BY=${1:-8}; O=/tmp/arm; C=()
for a in aarch64 x86_64; do mkdir -p $O/$a; rm -f $O/$a/same117
    for f in dev/bench/same117 engine/Imprints engine/Bodies engine/AudioFile; do python3 -m ziglang c++ -target $a-linux-musl -std=c++17 -O2 -w -ffp-contract=off -I. -c $f.cpp -o "$O/$a/$(basename $f).o" & C+=($!); done; done
for c in "${C[@]}"; do wait "$c" || exit 1; done
for a in aarch64 x86_64; do python3 -m ziglang c++ -target $a-linux-musl $O/$a/*.o -o $O/$a/same117 || exit 1; done
N=$(nproc); for i in $(seq 0 $((N - 1))); do "$Q" $O/aarch64/same117 $((BY * N)) $((BY * i + 1)) > $O/arm.$i & done; wait
for i in $(seq 0 $((N - 1))); do $O/x86_64/same117 $((BY * N)) $((BY * i + 1)) > $O/intel.$i & done; wait
cat $O/arm.? | sort -n > $O/arm.txt; cat $O/intel.? | sort -n > $O/intel.txt
echo "$(comm -12 <(sort $O/arm.txt) <(sort $O/intel.txt) | wc -l) of $(wc -l < $O/intel.txt) presets the same to the last bit"; diff $O/intel.txt $O/arm.txt | grep "^<" | head -20 | cut -c1-80; cmp -s $O/arm.txt $O/intel.txt
