# The Morph instruments added in 1.5, made from TapparSAW's own sounds (tools/renders_15.cpp), no recordings.
# Renders the sources, works out their bodies and tone maps with tools/bodies.cpp, and appends them after the 33 of 1.4 in
# engine/Bodies.cpp and engine/Imprints.cpp. Safe to run again: it replaces its own earlier block. Run from the repository root.
set -e
D=${1:-/tmp/r15}; mkdir -p "$D"
g++ -std=c++17 -O2 -w -I. tools/renders_15.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/renders && /tmp/renders "$D"
g++ -std=c++17 -O2 -w -I. -DBODIES_TOOL tools/bodies.cpp engine/AudioFile.cpp -o /tmp/bodies
C3=130.81; C4=261.63
NEW=("~Reese Tear@$C3=$D/reese.wav" "~Neuro Grind@$C3=$D/neuro.wav" "~Hoover Rasp@$C3=$D/hoover.wav" "~Talking Bass@$C3=$D/talking.wav" "~Metal Snarl@$C3=$D/metal.wav" "~Liquid Round@$C3=$D/liquid.wav" "~Foghorn@$C3=$D/foghorn.wav"
     "~Tape Warmth@$C4=$D/tape.wav" "~Vinyl Dust@$C4=$D/vinyl.wav" "~Grain Cloud@$C4=$D/grains.wav" "~Tube Glow@$C4=$D/tube.wav" "~Soft Air@$C4=$D/air.wav" "~Analog Drift@$C4=$D/drift.wav")
/tmp/bodies b "${NEW[@]}" > /tmp/bodies15.cpp
MAPS=(); for a in "${NEW[@]}"; do a=${a#\~}; MAPS+=("${a%%@*}=${a#*=}"); done
/tmp/bodies m "${MAPS[@]}" > /tmp/maps15.txt
python3 - <<'EOF'
import re
first = 34  # n1..n33 are the instruments of 1.4
mark = "// 1.5: made from TapparSAW's own sounds by tools/renders_15.cpp, no recordings"
new = open('/tmp/bodies15.cpp').read()
defs = new[new.index('const float n1[]'):new.index('const Packed kPacked[]')]
rows = new[new.index('const Packed kPacked[] = {\n') + 27:new.index('};\n} // namespace')]
shift = lambda s: re.sub(r'\b([nt])(\d+)\b', lambda m: m.group(1) + str(int(m.group(2)) + first - 1), s)
defs, rows = shift(defs), shift(rows)
b = open('engine/Bodies.cpp').read()
if mark in b:  # take out the earlier run
    b = b[:b.index(mark)] + b[b.index('const Packed kPacked[]'):]
    b = b[:b.index('    ' + mark)] + b[b.index('};\n} // namespace'):]
b = b.replace('const Packed kPacked[]', mark + '\n' + defs + 'const Packed kPacked[]', 1)
b = b.replace('};\n} // namespace', '    ' + mark + '\n' + rows + '};\n} // namespace', 1)
open('engine/Bodies.cpp', 'w').write(b)
i = open('engine/Imprints.cpp').read()
end = '};\nconst int kNumBuiltIns'
if mark in i: i = i[:i.index('    ' + mark)] + i[i.index(end):]
i = i.replace(end, '    ' + mark + '\n' + open('/tmp/maps15.txt').read() + end, 1)
open('engine/Imprints.cpp', 'w').write(i)
EOF
