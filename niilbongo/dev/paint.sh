#!/bin/bash
# What the window shows after it was drawn part by part, against the same window drawn anew (see paint/Paint.h). Windows' side runs under Wine, the Mac's on GNUstep:
#   bash niilbongo/dev/paint.sh [events] [first seed] [seeds]     used at random, `seeds` runs on each side (600 events, seeds 1 to 8)
#   bash niilbongo/dev/paint.sh every [size in %]                 the mouse over every place of every page (100)
# "SIDES=win" or "SIDES=mac" for one side alone. Four programs at a time; what they say and, on a find, their pictures are in $TMPDIR/niilbongo-paint. Needs a display (:9 if none is named).
cd "$(dirname "$0")/../.." || exit 1
root=$PWD out=${TMPDIR:-/tmp}/niilbongo-paint sides=${SIDES:-win mac}; export DISPLAY=${DISPLAY:-:9}; rm -rf "$out"; mkdir -p "$out"; pgrep Xvfb >/dev/null || { (Xvfb :9 -screen 0 2400x1600x24 >/dev/null 2>&1 &); sleep 1; }
flags='-std=c++17 -O1 -w -DPRODUCT_NAME="NiilBongo" -DNB_NO_NET -I.'
win() { python3 -m ziglang c++ -target x86_64-windows-gnu $flags -D_USE_MATH_DEFINES niilbongo/dev/paint/PaintWin.cpp -lgdi32 -luser32 -lgdiplus -lole32 -loleaut32 -lcomdlg32 -lshell32 -lwinmm -ladvapi32 -luuid -o "$out/win.exe"; }
mac() { g++ -x objective-c++ $(gnustep-config --objc-flags | sed 's/-Wimport//;s/-Wstrict-selector-match//;s/-MMD -MP//') $flags -DGNUSTEP -fobjc-exceptions -DTAPPARSAW_VIEW=NiilBongoView_paint niilbongo/dev/paint/PaintMac.mm -o "$out/mac.exe" $(gnustep-config --gui-libs) -lpthread; }
for s in $sides; do $s > "$out/$s.txt" 2>&1 & done; wait; for s in $sides; do [ -f "$out/$s.exe" ] || { grep -E "error|undefined" "$out/$s.txt" | cut -c1-300 | head -20; echo "$s: not built"; exit 1; }; done
one() { # <side> <which of four> <arguments>
    local s=$1 n=$2 places=(0,0 1100,0 0,800 1100,800); shift 2; mkdir -p "$out/$s$n/.fonts"; cp ui/fonts/*.ttf "$out/$s$n/.fonts"; cd "$out/$s$n" || return
    if [ "$s" = win ]; then env -i PATH=/usr/bin:/bin HOME="$HOME" LANG=C.UTF-8 LC_ALL=C.UTF-8 DISPLAY="$DISPLAY" WINEDEBUG=-all PAINT_AT="${places[$n]}" timeout -s KILL 900 wine ../win.exe "$@" 2> errors.txt | tr -d '\r' > out.txt
    else HOME=$PWD timeout -s KILL 900 ../mac.exe "$@" -GSFontAntiAlias NO > out.txt 2> errors.txt; fi
}
[[ $sides != *mac* ]] || pgrep -x gpbs >/dev/null || { gpbs >/dev/null 2>&1; sleep 1; } # GNUstep's helper for the clipboard: four programs that start it at once get in each other's way
bad=0; for s in $sides; do
    for n in 0 1 2 3; do if [ "$1" = every ]; then one $s $n pages $n 4 "${2:-100}" & else seeds=${3:-8}; from=$((seeds * n / 4)) to=$((seeds * (n + 1) / 4)); [ $to -gt $from ] && one $s $n $((${2:-1} + from)) $((to - from)) "${1:-600}" & fi; done; wait
    for n in 0 1 2 3; do o="$out/$s$n/out.txt"; [ -f "$o" ] || continue; grep "^FAIL" "$o" | cut -c1-700; last=$(tail -n 1 "$o"); echo "$s: ${last:-nothing}"; [[ "$last" =~ :\ [1-9][0-9]*\ looks,\ 0\ failed ]] || bad=1; done
done; [ $bad = 0 ] && echo "all the same" || echo "NOT THE SAME, see $out"; exit $bad
