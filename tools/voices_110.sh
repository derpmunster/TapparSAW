# The Morph voices added in 1.10, sung by formant synthesis (tools/voices_110.cpp), no recordings. Renders the sources, works
# out their bodies and tone maps with tools/bodies.cpp, and appends them after the 46 instruments of 1.4 and 1.5 in
# engine/Bodies.cpp and engine/Imprints.cpp. Safe to run again: it replaces its own earlier block. Run from the repository root.
# (tools/bodies_15.sh replaces everything after its own mark: run it first if both are ever run again.)
set -e
D=${1:-/tmp/v110}; mkdir -p "$D"
g++ -std=c++17 -O2 -w -I. tools/voices_110.cpp -o /tmp/voices && /tmp/voices "$D"
g++ -std=c++17 -O2 -w -I. -DBODIES_TOOL tools/bodies.cpp engine/AudioFile.cpp -o /tmp/bodies
C2=65.41; C3=130.81; C4=261.63
NEW=("~Choir Aah@$C3=$D/choir_aah.wav" "~Choir Ooh@$C3=$D/choir_ooh.wav" "~Angel Eeh@$C4=$D/angel_eeh.wav" "~Solo Aah@$C3=$D/solo_aah.wav"
     "~Vowel Walk@$C3=$D/vowel_walk.wav" "~Breathy Aah@$C4=$D/breathy_aah.wav" "~Hum@$C3=$D/hum.wav" "~Bass Ooh@$C2=$D/bass_ooh.wav")
/tmp/bodies b "${NEW[@]}" > /tmp/bodies110.cpp
MAPS=(); for a in "${NEW[@]}"; do a=${a#\~}; MAPS+=("${a%%@*}=${a#*=}"); done
/tmp/bodies m "${MAPS[@]}" > /tmp/maps110.txt
python3 - <<'EOF'
import re
first = 47  # n1..n46 are the instruments of 1.4 and 1.5
mark = "// 1.10: the Voices group, sung by formant synthesis in tools/voices_110.cpp, no recordings"
new = open('/tmp/bodies110.cpp').read()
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
i = i.replace(end, '    ' + mark + '\n' + open('/tmp/maps110.txt').read() + end, 1)
open('engine/Imprints.cpp', 'w').write(i)
EOF
