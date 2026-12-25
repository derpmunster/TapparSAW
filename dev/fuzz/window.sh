#!/bin/bash
# After any change to what the window says or does: is every line at the bottom narrow enough (Hints.cpp), does every word fit into its place without running into another one (Texts.cpp), and does every
# control and button answer to everything a hand does with it (Habits.cpp)? From the repository root: bash dev/fuzz/window.sh   (half a minute, no screen needed). Every line must end in "0 failed".
cd "$(dirname "$0")/../.." || exit; O=/tmp/fz/window; T=$O/panel; mkdir -p $T/ui; F="-std=c++17 -O1 -w"
ln -sfn "$PWD/engine" $T/engine; for f in Panel.cpp Panel.h Platform.h Controls.h Fonts.h FontData.h Hints.h Skins.h Wordmark.h; do ln -sf "$PWD/ui/$f" $T/ui/$f; done; ln -sf "$PWD/dev/fuzz/NullGdi.h" $T/ui/MacGdi.h
# The window's class with nothing private, and two places that tell a test what is written
{ printf '#ifndef TOLD\n#define TOLD(...)\n#define DOTS(...)\n#endif\n'; sed -e 's/^class PanelImpl/struct PanelImpl/; s/^private:/public:/' -e 's/^\(    void text(Graphics& g, const std::wstring& s, const Box& b, .*{\)$/\1 TOLD(s, b, size, (int)al, style)/' \
  -e 's/^\(    static std::wstring fit(const std::wstring& s, float size, float w) { if (type::width(s, size) <= w) return s;\)/\1 DOTS(s, size, w)/' ui/Panel.cpp; } > $T/ui/Open.cpp
[ "$(grep -c '^[^#].*\(TOLD(s, b\|DOTS(s, size\)' $T/ui/Open.cpp)" = 2 ] || { echo "Panel.cpp writes its words another way now: see window.sh. 1 failed"; exit 1; }
B=(); for f in Imprints Bodies AudioFile; do g++ $F -I. -c engine/$f.cpp -o $O/$f.o & B+=($!); done; for f in Hints Texts Habits; do rm -f $O/$f; g++ $F -I$T -I$T/ui -Idev/fuzz -I. -c dev/fuzz/$f.cpp -o $O/$f.o & B+=($!); done; for b in "${B[@]}"; do wait "$b" || { echo "it does not compile: 1 failed"; exit 1; }; done
for f in Hints Texts Habits; do ( g++ $O/$f.o $O/Imprints.o $O/Bodies.o $O/AudioFile.o -lpthread -o $O/$f && H=$(mktemp -d $O/home.XXXXXX) && HOME=$H $O/$f 2>&1 | tail -12 ) & done; wait
