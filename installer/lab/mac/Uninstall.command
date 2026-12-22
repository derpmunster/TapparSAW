#!/bin/bash
# Removes @NAME@ from this Mac: the plugins, the guide, the MIDI files and this script. What you made yourself stays: presets, sounds, settings.
#   With --yes it asks nothing.
name="@NAME@"; id="@ID@"; home="/Library/Application Support/$name"; vst3=/Library/Audio/Plug-Ins/VST3; into="Contents/Resources/FL/Plugins/Fruity/Generators"
own=("$home/FL Studio/$name"/*) # the files that were put into FL Studio, by name

there=(); studios=(); for app in /Applications/*.app /Applications/*/*.app; do [ -d "$app/$into/$name" ] && studios+=("$app/$into/$name"); done
for d in "${studios[@]}" "$vst3/$name.vst3" "$home"; do [ -e "$d" ] && there+=("$d"); done
if [ ${#there[@]} = 0 ]; then echo "$name is not on this Mac."; exit 0; fi
echo "This removes $name:"; printf '    %s\n' "${there[@]}"; echo "Your own presets, sounds and settings stay."; echo
if [ "$1" != --yes ]; then read -r -p "Remove it? Type y and press Return: " answer; case "$answer" in y|Y|yes|Yes) ;; *) echo "Nothing was removed."; exit 0 ;; esac; fi
root=(); if [ "$EUID" != 0 ]; then echo "Type the password of your Mac and press Return. Nothing shows while you type."; sudo -v || exit 1; root=(sudo); fi

# Only files we put there: by name in FL Studio, elsewhere those in the installer's own records. A folder goes when nothing else is in it
for d in "${studios[@]}"; do for f in "${own[@]}"; do "${root[@]}" rm -f "$d/${f##*/}"; done; "${root[@]}" rmdir "$d" 2> /dev/null; done
for part in fl vst3 support; do
    place=$home; [ $part = vst3 ] && place=$vst3
    if cd "$place" 2> /dev/null; then # the records name everything from there on
        pkgutil --only-files --files "$id.$part" 2> /dev/null | tr '\n' '\0' | "${root[@]}" xargs -0 rm -f --
        pkgutil --only-dirs --files "$id.$part" 2> /dev/null | sort -r | tr '\n' '\0' | "${root[@]}" xargs -0 rmdir -- 2> /dev/null; cd /
    fi
    "${root[@]}" pkgutil --forget "$id.$part" > /dev/null 2>&1
done
"${root[@]}" rmdir "$home" 2> /dev/null

left=(); for d in "${there[@]}"; do [ -e "$d" ] && left+=("$d"); done
if [ ${#left[@]} = 0 ]; then echo "$name was removed."; exit 0; fi
echo "These are still there, because macOS did not let this change them or because they hold files that are not ours:"; printf '    %s\n' "${left[@]}"
[ -t 1 ] && for d in "${left[@]}"; do open -R "$d"; done
exit 1
