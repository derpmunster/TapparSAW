#!/bin/bash
# The whole engine test in a fraction of the time: every block of tests/EngineTest.cpp's main() stands alone, so four
# processes share them out between themselves, each taking the next block nobody has (a claimed block leaves a file behind).
#   dev/enginetest.sh            all of it, about two minutes on four cores
#   dev/enginetest.sh 455 533    only the blocks that start between these lines of tests/EngineTest.cpp
# Blocks that time the engine itself run alone at the end. What each block printed: /tmp/et/<line>.txt.
cd "$(dirname "$0")/.." || exit 1
D=/tmp/et; rm -rf $D; mkdir -p $D
# The test is compiled in as many parts as there are cores, each with its share of the blocks, and only the blocks asked for: one block is there in ten seconds.
N=$(nproc); python3 - "$D" "$N" "${1:-0}" "${2:-99999}" <<'P' || exit 1
import re, sys
D, parts, lo, hi = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]); L = open('tests/EngineTest.cpp').read().split('\n'); at = next(i for i, l in enumerate(L) if l.startswith('int main('))
starts = [i for i in range(at + 1, len(L)) if re.match(r'    (\{|if \(argc > 1\) \{)', L[i])]; ends = [i for i in range(at + 1, len(L)) if re.match(r'    (//|printf)', L[i])]; parts = max(1, min(parts, sum(lo <= i + 1 <= hi for i in starts) // 6)); out = [[] for _ in range(parts)]; size = [0] * parts
for n, i in enumerate(starts):
    if not lo <= i + 1 <= hi: continue
    j = min([starts[n + 1] if n + 1 < len(starts) else len(L)] + [e for e in ends if e > i]); B = L[i:j]
    B[0] = B[0].replace('if (argc > 1)', f'if (argc > 1 && mine({i + 1}))') if B[0].startswith('    if') else f'    if (mine({i + 1})) ' + B[0][4:]
    k = size.index(min(size)); size[k] += sum(map(len, B)); out[k].append(f'#line {i + 1} "tests/EngineTest.cpp"\n' + '\n'.join(B))
share = r'''#include <chrono>
#include <fcntl.h>
#include <unistd.h>
bool mine(int line) { // is this block ours? the first process to make its file has it
    static auto since = std::chrono::steady_clock::now(); static int was = 0; const auto now = std::chrono::steady_clock::now();
    if (was) printf("      [line %d: %.1f s]\n", was, std::chrono::duration<double>(now - since).count()); fflush(stdout); was = 0; since = now;
    const bool alone = strstr(getenv("ET_ALONE"), ("," + std::to_string(line) + ",").c_str()); if (line < 0 || alone != (getenv("ET_LAST") != nullptr)) return false;
    const std::string f = std::string(getenv("ET_DIR")) + "/" + std::to_string(line) + ".txt"; const int fd = open(f.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644); if (fd < 0) return false;
    dup2(fd, 1); close(fd); was = line; return true;
}
'''
for k in range(parts):
    main = 'int main(int argc, char** argv) { ' + ' '.join(f'part{i}(argc, argv);' for i in range(parts)) + ' mine(-1); }\n' if k == 0 else ''
    open(f'{D}/part{k}.cpp', 'w').write('#line 1 "tests/EngineTest.cpp"\n' + '\n'.join(L[:at]) + '\n' + (share if k == 0 else 'bool mine(int line);\n') + ''.join(f'void part{i}(int argc, char** argv);\n' for i in range(parts)) + f'void part{k}(int argc, char** argv) {{\n' + '\n'.join(out[k]) + '\n}\n' + main)
P
B=(); for f in "$D"/part*.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp; do g++ -std=c++17 -O2 -w -I tests -I . -c "$f" -o "$D/$(basename "$f" .cpp).o" & B+=($!); done
for b in "${B[@]}"; do wait "$b" || exit 1; done; g++ "$D"/*.o -lpthread -o $D/et || exit 1
ulimit -s 1024 # a program on Windows has 1 MB for what stands on its stack: a whole Instrument there (3 MB) must fall over here too, not only at GitHub's
export ET_DIR=$D
export ET_ALONE=",$(grep -n '^    { // \(voices on several cores\|the helpers are woken\)' tests/EngineTest.cpp | cut -d: -f1 | paste -sd,),"
P=(); for i in $(seq "$N"); do $D/et > $D/end.$i 2> $D/err.$i & P+=($!); done
bad=0; for p in "${P[@]}"; do wait "$p"; r=$?; [ $r -gt 128 ] && { echo "a process stopped with exit $r"; bad=1; }; done
ET_LAST=1 $D/et > $D/end.last 2> $D/err.last
cat $D/err.* | head; F=$(ls $D | grep -E '^[0-9]+\.txt$' | sort -n)
(cd $D; cat $F < /dev/null) > $D/all.txt; echo "$(grep -c '^PASS' $D/all.txt) passed, $(grep -c '^FAIL' $D/all.txt) failed, $(echo "$F" | wc -l) blocks"; grep '^FAIL' $D/all.txt; grep -hE '^\s+\[line' $D/all.txt $D/end.* | sort -t: -k2 -rn | head -5
[ $bad = 0 ] && ! grep -q '^FAIL' $D/all.txt
