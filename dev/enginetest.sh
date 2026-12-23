#!/bin/bash
# The whole engine test in a fraction of the time: every block of tests/EngineTest.cpp's main() stands alone, so four
# processes share them out between themselves, each taking the next block nobody has (a claimed block leaves a file behind).
#   dev/enginetest.sh            all of it, about two minutes on four cores
#   dev/enginetest.sh 455 533    only the blocks that start between these lines of tests/EngineTest.cpp
# Blocks that time the engine itself run alone at the end. What each block printed: /tmp/et/<line>.txt.
cd "$(dirname "$0")/.." || exit 1
D=/tmp/et; rm -rf $D; mkdir -p $D
python3 - "$D/EngineTest.cpp" <<'P'
import re, sys
L = open('tests/EngineTest.cpp').read().split('\n'); at = next(i for i, l in enumerate(L) if l.startswith('int main('))
for i in range(at + 1, len(L)):
    if re.match(r'    \{', L[i]): L[i] = f'    if (mine({i + 1})) ' + L[i][4:]
    elif L[i].startswith('    if (argc > 1) {'): L[i] = L[i].replace('if (argc > 1)', f'if (argc > 1 && mine({i + 1}))')
share = r'''#include <chrono>
#include <fcntl.h>
#include <unistd.h>
static bool mine(int line) { // is this block ours? the first process to make its file has it
    static auto since = std::chrono::steady_clock::now(); static int was = 0; const auto now = std::chrono::steady_clock::now();
    if (was) printf("      [line %d: %.1f s]\n", was, std::chrono::duration<double>(now - since).count()); fflush(stdout); was = 0; since = now;
    const int from = atoi(getenv("ET_FROM")), to = atoi(getenv("ET_TO")); const bool alone = strstr(getenv("ET_ALONE"), ("," + std::to_string(line) + ",").c_str()); if (line < from || line > to || alone != (getenv("ET_LAST") != nullptr)) return false;
    const std::string f = std::string(getenv("ET_DIR")) + "/" + std::to_string(line) + ".txt"; const int fd = open(f.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644); if (fd < 0) return false;
    dup2(fd, 1); close(fd); was = line; return true;
}
'''
L.insert(at, share); open(sys.argv[1], 'w').write('\n'.join(L))
P
g++ -std=c++17 -O2 -w -I tests -I . $D/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o $D/et || exit 1
export ET_DIR=$D ET_FROM=${1:-0} ET_TO=${2:-99999}
export ET_ALONE=",$(grep -n '^    { // voices on several cores' tests/EngineTest.cpp | cut -d: -f1),"
P=(); for i in $(seq "$(nproc)"); do $D/et > $D/end.$i 2> $D/err.$i & P+=($!); done
bad=0; for p in "${P[@]}"; do wait "$p"; r=$?; [ $r -gt 128 ] && { echo "a process stopped with exit $r"; bad=1; }; done
ET_LAST=1 $D/et > $D/end.last 2> $D/err.last
cat $D/err.* | head; F=$(ls $D | grep -E '^[0-9]+\.txt$' | sort -n)
(cd $D; cat $F < /dev/null) > $D/all.txt; echo "$(grep -c '^PASS' $D/all.txt) passed, $(grep -c '^FAIL' $D/all.txt) failed, $(echo "$F" | wc -l) blocks"; grep '^FAIL' $D/all.txt; grep -hE '^\s+\[line' $D/all.txt $D/end.* | sort -t: -k2 -rn | head -5
[ $bad = 0 ] && ! grep -q '^FAIL' $D/all.txt
