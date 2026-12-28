#!/bin/bash
# Every page of the window for a look at its layout: normal and tall, all looks, sub-pages and the keyboard.
#   bash dev/pictures/review.sh <folder>      after dev/buildfl.sh; uses guide.sh's tools. Pictures at 150 %.
OUT=$(realpath -m "$1"); cd "$(dirname "$0")/../.." || exit; ROOT=$PWD; mkdir -p "$OUT" /tmp/b
export WDISPLAY=:91 WTIME=100
pgrep -f "Xvfb :91" > /dev/null || (Xvfb :91 -screen 0 2400x1600x24 > /dev/null 2>&1 &); sleep 1
[ /tmp/b/Shots.exe -nt dev/pictures/Shots.cpp ] || python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -w -Ithird_party/flsdk dev/pictures/Shots.cpp -lgdi32 -luser32 -ladvapi32 -lole32 -o /tmp/b/Shots.exe || exit
pic() { local name=$1 look=$2; shift 2
    (cd /tmp/b && bash "$ROOT/dev/w.sh" Shots.exe TapparSAW_x64.dll "rev_${name}_" "$look,150" "$@" move 700 640 pump 120 shot s < /dev/null > "rev_$name.log" 2>&1
     convert "rev_${name}_s.bmp" "$OUT/$name.png" && rm -f "rev_${name}_s.bmp") &
    while [ "$(jobs -rp | wc -l)" -ge 3 ]; do wait -n; done; }
preset() { echo "find ${1// /|} pump 200 click 420 156 pump 300 find | pump 200"; }
reg() { wait; bash dev/w.sh reg add 'HKCU\Software\TapparSAW' /v "$1" /t REG_DWORD /d "$2" /f > /dev/null 2>&1; }
SYNTH="click 789 36 pump 250" SEQ="click 870 36 pump 250" MORPH="click 954 36 pump 250" FX="click 1013 36 pump 250"
for t in 0 1; do T=$([ $t = 1 ] && echo tall || echo low); reg "Preset list" $t; reg "Skin" 0
    pic ${T}_browser 0 $(preset "Colossus")
    pic ${T}_synth 0 $(preset "Colossus") $SYNTH
    pic ${T}_synth_piano 0 $(preset "Concert Grand") $SYNTH
    pic ${T}_synth_guitar 0 $(preset "Funk Guitar Chops") $SYNTH
    pic ${T}_synth_lfo2 0 $(preset "Pump Quarter") $SYNTH click 888 299 pump 200
    pic ${T}_sequence 0 $(preset "Nine Lives") $SEQ
    pic ${T}_arpeggiator 0 $(preset "Endless Arp") $SEQ
    pic ${T}_axechops 0 $(preset "Colossus") $SEQ click 507 101 pump 300
    pic ${T}_morph 0 $(preset "Living Strings") $MORPH on 60 render 60
    pic ${T}_fx 0 $(preset "Infinite Wall") $FX on 48 render 60
    pic ${T}_unison 0 $(preset "Colossus") $SYNTH click 344 98 pump 250
    pic ${T}_editor 0 $(preset "Night Drive") $SYNTH click 289 98 pump 250
    pic ${T}_compressor 0 $(preset "Infinite Wall") $FX click $([ $t = 1 ] && echo 316 || echo 791) 477 pump 250 on 48 render 60
done
reg "Keyboard" 1; pic keyboard 0 $(preset "Colossus") $SYNTH; reg "Keyboard" 0
for s in 1 2; do L=$([ $s = 1 ] && echo dark || echo light); for p in browser:pump\ 1 synth:$(echo $SYNTH | tr ' ' '|') sequence:$(echo $SEQ | tr ' ' '|') fx:$(echo $FX | tr ' ' '|'); do wait; pic ${L}_${p%%:*} $s $(preset "Nine Lives") $(echo ${p#*:} | tr '|' ' '); done; done; wait
reg "Preset list" 1; reg "Skin" 0; ls "$OUT" | wc -l
