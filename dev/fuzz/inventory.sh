#!/bin/bash
# Every control and button with its page, place and hint (Inventory.cpp), as a table. From the repository root: bash dev/fuzz/inventory.sh > list.tsv   (half a minute, no screen needed)
cd "$(dirname "$0")/../.." || exit; O=/tmp/fz/inventory; T=$O/panel; mkdir -p $T/ui; F="-std=c++17 -O1 -w"
ln -sfn "$PWD/engine" $T/engine; for f in Panel.cpp Panel.h Platform.h Controls.h Fonts.h FontData.h Hints.h Skins.h Wordmark.h; do ln -sf "$PWD/ui/$f" $T/ui/$f; done; ln -sf "$PWD/dev/fuzz/NullGdi.h" $T/ui/MacGdi.h
sed -e 's/^class PanelImpl/struct PanelImpl/; s/^private:/public:/' ui/Panel.cpp > $T/ui/Open.cpp
for f in Imprints Bodies AudioFile; do g++ $F -I. -c engine/$f.cpp -o $O/$f.o & done; g++ $F -I$T -I$T/ui -Idev/fuzz -I. -c dev/fuzz/Inventory.cpp -o $O/Inventory.o & wait
g++ $O/*.o -lpthread -o $O/inventory && HOME=$(mktemp -d) $O/inventory
