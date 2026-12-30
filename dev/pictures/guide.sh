#!/bin/bash
# The window pictures of the user's guide, 1680 x 1353 or, the lower window, 1680 x 1008 (at 150 %):
#   bash dev/pictures/guide.sh <folder> [name ...]        all of them, or the ones named; about a minute
# Needs dev/buildfl.sh first (the plugin), Wine, Xvfb and ImageMagick. What to click is in dev/pictures/Shots.cpp's words, at 100 %.
# "app", the lower part of the standalone app with its keyboard, is not here: run /tmp/b/TapparSAW.exe (dev/buildapp.sh) on the same
# screen after a picture run, which leaves the size at 150 %, click a preset with xdotool, and cut the bottom out of `import -window root`.
# "snapshot", only by its name, makes the VST3's own small picture anew (vst3/Snapshots), which Cubase and Nuendo show in their list of instruments.
# A run leaves the size and the look behind in the Wine folder; dev/fltest.sh sets them back.
[ -n "$1" ] || { sed -n 2,8p "$0"; exit 1; }
OUT=$(realpath -m "$1"); shift; ONLY=" $* "; cd "$(dirname "$0")/../.." || exit; ROOT=$PWD; mkdir -p "$OUT" /tmp/b
export WDISPLAY=:91 WTIME=100
pgrep -f "Xvfb :91" > /dev/null || (Xvfb :91 -screen 0 2400x1600x24 > /dev/null 2>&1 &); sleep 1
[ /tmp/b/Shots.exe -nt dev/pictures/Shots.cpp ] || python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -Ithird_party/flsdk dev/pictures/Shots.cpp \
    -lgdi32 -luser32 -ladvapi32 -lole32 -o /tmp/b/Shots.exe || exit

pic() { # pic <name> <look: 0 Classic, 1 Dark, 2 Light> commands...
    local name=$1 look=$2; shift 2
    [ "$ONLY" = "  " ] || [[ "$ONLY" == *" $name "* ]] || return 0
    (cd /tmp/b && bash "$ROOT/dev/w.sh" Shots.exe TapparSAW_x64.dll "guide_${name}_" "$look,150" "$@" move 700 640 pump 120 shot s < /dev/null > "guide_$name.log" 2>&1
     convert "guide_${name}_s.bmp" "$OUT/$name.png" && rm -f "guide_${name}_s.bmp") &
    while [ "$(jobs -rp | wc -l)" -ge 3 ]; do wait -n; done
}
preset() { echo "find ${1// /|} pump 200 click 420 156 pump 300 find | pump 200"; } # the only one of its name in the list
SYNTH="click 789 36 pump 250" SEQ="click 870 36 pump 250" MORPH="click 954 36 pump 250" FX="click 1013 36 pump 250"
WAVE="drag $(python3 -I - <<'PY'
# a wave drawn by hand, smooth between these points
q = [(16, 256), (32, 232), (59, 189), (99, 169), (139, 179), (179, 203), (212, 215), (259, 208), (325, 184), (392, 165), (439, 159), (479, 173), (519, 223), (565, 309),
     (605, 371), (645, 389), (685, 379), (725, 352), (759, 345), (805, 351), (859, 368), (925, 387), (985, 399), (1025, 389), (1059, 357), (1085, 309), (1103, 264)]
for i in range(len(q) - 1):
    a, b, c, d = q[max(0, i - 1)], q[i], q[i + 1], q[min(len(q) - 1, i + 2)]
    for t in (0, 1/6, 1/3, 1/2, 2/3, 5/6):
        print(*(round(.5 * (2*b[k] + (c[k] - a[k])*t + (2*a[k] - 5*b[k] + 4*c[k] - d[k])*t*t + (3*b[k] - a[k] - 3*c[k] + d[k])*t**3)) for k in (0, 1)), end=" ")
print(*q[-1])
PY
) end"

taller() { # the window's height is one setting for all the windows too
    wait; bash dev/w.sh reg add 'HKCU\Software\TapparSAW' /v "Preset list" /t REG_DWORD /d "$1" /f > /dev/null 2>&1
}
rm -rf "${WHOME:-$HOME}/.wine/drive_c/users/$(whoami)/Documents/TapparSAW/Presets" # what dev/fltest.sh saved there
taller 1 # 1680 x 1353, as it opens on a screen with room for it
pic concert 0 $(preset "Concert Grand") click 80 259 pump 200
pic padwide 0 $(preset "Aurora Supersaw") click 80 215 pump 200 click 240 141 pump 200
pic synth 0 $(preset "Concert Grand") $SYNTH
pic punch 0 $(preset "Isotope") $SYNTH on 57 render 40
pic lfos 0 $(preset "Colossus") $SYNTH # LFO 2 at work, 1 and 3 quiet
pic acid 0 $(preset "Warehouse Box") $SYNTH
pic nine 0 $(preset "Nine Lives") $SEQ
pic endless 0 $(preset "Endless Arp") $SEQ
pic phrases 0 $(preset "Colossus") $SEQ click 507 101 pump 300 click 200 316 pump 200 click 632 364 pump 200 click 640 108 pump 50 render 45
pic licks 0 $(preset "Funk Guitar Chops") $SEQ on 57 render 100
pic violins 0 $(preset "Living Strings") $MORPH on 60 render 60
pic fx 0 $(preset "Living Strings") $FX on 60 render 60
taller 0
pic unison 0 $(preset "Colossus") $SYNTH click 344 98 pump 250
pic bass 0 $(preset "Fingered Electric Bass") $SYNTH
pic editor 0 $(preset "Night Drive") $SYNTH click 289 98 pump 250 $WAVE pump 200
pic vowel 0 $(preset "Cathedral Aahs") $SYNTH
pic cross 0 $(preset "Torn Banner") $SYNTH on 57 render 40 # 1.23: Osc 2 in sync, the filter in two rows
pic rotate 0 $(preset "Four Corners") $SEQ on 57 render 40
pic fm 0 $(preset "Hollow Point Bass") $SYNTH on 45 render 40 # 1.24: the FM bass with its six knobs
pic tables 0 $(preset "Slow Prism") $SYNTH on 57 render 60 # moving wavetables on Osc 1 and 2, LFO 2 on Wave pos
pic starts 0 $(preset "Harp Before Strings") $SYNTH on 57 render 30 # Noise type Pluck
pic hits 0 $(preset "Minor Palace Hit") $MORPH on 60 render 30 # an orchestra hit in Morph
pic organ 0 $(preset "Smoke Room") $SYNTH on 57 on 60 on 64 render 40 # 1.25: the organ with its nine drawbars
pic rotary 0 $(preset "Smoke Room") $FX on 57 on 60 render 40 # the chorus as a rotary speaker
pic clav 0 $(preset "Mirror Strut") $SYNTH on 57 render 20 # the clav with its six knobs
pic choir 0 $(preset "Cathedral Aahs") $MORPH on 60 render 60
pic compressor 0 $(preset "Infinite Wall") $FX click 791 477 pump 250 on 48 render 60
pic controller 0 fldevice "A-PRO 1" click 716 36 pump 200 key 40 key 40 key 40 key 39 key 38 key 13 click 1071 36 pump 300 click 490 96 pump 300
wait # the look is one setting for all the windows, so each of these two is made by itself
pic dark 1 $(preset "Night Drive") $SYNTH
wait
pic light 2 $(preset "Living Strings") $MORPH on 60 render 60
[[ "$ONLY" == *" snapshot "* ]] && pic snapshot 0 $(preset "Colossus") $SYNTH; wait
[ -e "$OUT/snapshot.png" ] && for s in "280x168 " "560x336 _2.0x"; do convert "$OUT/snapshot.png" -filter Lanczos -resize "${s% *}" -strip "vst3/Snapshots/5A1D7C3E94B24F60A7E3518C2F6D09B1_snapshot${s#* }.png"; done
ls "$OUT"
