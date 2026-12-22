#!/bin/bash
# Puts @NAME@ into every FL Studio in Applications. The installer runs this. Run it yourself, with a double click, after you have
# updated FL Studio or installed another one: an update of FL Studio takes away the plugins that were added to it.
name="@NAME@"; from="/Library/Application Support/$name/FL Studio/$name"; into="Contents/Resources/FL/Plugins/Fruity/Generators"

studios=(); for app in /Applications/*.app /Applications/*/*.app; do [ -d "$app/$into" ] && studios+=("$app"); done
if [ ${#studios[@]} = 0 ]; then echo "There is no FL Studio in Applications."; exit 0; fi
root=(); if [ "$EUID" != 0 ]; then
    echo "This puts $name into FL Studio. Type the password of your Mac and press Return. Nothing shows while you type."
    sudo -v || exit 1; root=(sudo)
fi

put() { # each file is swapped in whole, so an FL Studio that is running keeps the one it has open until it quits
    local to="$1/$into/$name" f
    "${root[@]}" mkdir -p "$to" || return 1
    for f in "$from"/*; do "${root[@]}" cp -p "$f" "$to/new.tmp" && "${root[@]}" mv -f "$to/new.tmp" "$to/${f##*/}" && cmp -s "$f" "$to/${f##*/}" || return 1; done
}
refused=(); for app in "${studios[@]}"; do if put "$app"; then echo "$name is now in $app"; else refused+=("$app"); fi; done
if [ ${#refused[@]} = 0 ]; then [ -t 1 ] && echo && echo "In FL Studio: Options > Manage plugins > Find installed plugins."; exit 0; fi

# macOS protects one maker's apps from another's programs (App Management). The Finder may still copy, so hand over to it
for app in "${refused[@]}"; do echo "macOS did not let this change $app"; done
if [ -t 1 ]; then
    echo; echo "Copy it by hand: drag the folder $name from the Finder window \"FL Studio\" into the one called \"Generators\". Both are open now."
    for app in "${refused[@]}"; do open "$app/$into"; done; open -R "$from"
fi
exit 1
