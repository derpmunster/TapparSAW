# The three orchestra hits of 1.24 (tools/hits_124.cpp), played by the synth's own models, no recordings. Appends their bodies and tone maps after the 54 instruments of 1.4 to 1.10 in engine/Bodies.cpp and
# engine/Imprints.cpp. Safe to run again: it replaces its own earlier block. Run from the repository root.
set -e
D=${1:-/tmp/h124}; mkdir -p "$D"
g++ -std=c++17 -O2 -w -I. tools/hits_124.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/hits124 && /tmp/hits124 "$D"
g++ -std=c++17 -O2 -w -I. -DBODIES_TOOL tools/bodies.cpp engine/AudioFile.cpp -o /tmp/bodies
/tmp/bodies m "Hit Minor=$D/hit_minor.wav" "Hit Major=$D/hit_major.wav" "Hit Open=$D/hit_open.wav" > "$D/maps.txt"
python3 - "$D" <<'EOF'
import sys
D = sys.argv[1]; first = 55; mark = "// 1.24: orchestra hits, played by the synth's own brass and strings in tools/hits_124.cpp, no recordings"
L = open(D + '/bodies.txt').read().split('\n'); defs = rows = ''
for k in range(3):
    name, numbers, noise, row = L[4 * k:4 * k + 4]; n = first + k
    defs += f'const float n{n}[] = {numbers}; // {name[1:]}\nconst char t{n}[] =' + ''.join('\n    "%s"' % noise[i:i + 200] for i in range(0, len(noise), 200)) + ';\n'; rows += f'    {{{row}, n{n}, t{n}}},\n'
b = open('engine/Bodies.cpp').read()
if mark in b:
    b = b[:b.index(mark)] + b[b.index('const Packed kPacked[]'):]; b = b[:b.index('    ' + mark)] + b[b.index('};\n', b.index('    ' + mark)):]
b = b.replace('const Packed kPacked[]', mark + '\n' + defs + 'const Packed kPacked[]', 1); at = b.index('};\n', b.index('const Packed kPacked[]')); b = b[:at] + '    ' + mark + '\n' + rows + b[at:]
open('engine/Bodies.cpp', 'w').write(b)
i = open('engine/Imprints.cpp').read(); end = '};\nconst int kNumBuiltIns'
if mark in i: i = i[:i.index('    ' + mark)] + i[i.index(end):]
open('engine/Imprints.cpp', 'w').write(i.replace(end, '    ' + mark + '\n' + open(D + '/maps.txt').read() + end, 1))
EOF
