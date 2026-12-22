#!/bin/bash
# Tests a finished Mac package with real installs, into stand-in FL Studios: fresh, update, removal, each choice, a copy that macOS refuses.
# For GitHub's machines only: it installs into /Library and /Applications. It deletes nothing itself: between tests it moves what is there aside.
#   test.sh <the pkg> <the gathered folder it was made from> <folder with synth.ini> <open test> [<last published zip> [<last published pkg>]]
# The open test gets the installed FL Studio plugin and the installed VST3, and returns 0 when both work. Exit code = failed checks.
[ -n "$GITHUB_ACTIONS" ] || { echo "Only for a GitHub machine: this installs and removes things."; exit 99; }
here=$(cd "$(dirname "$0")" && pwd); full() { (cd "$(dirname "$1")" && echo "$PWD/$(basename "$1")"); }
pkg=$(full "$1"); files=$(cd "$2" && pwd); synth=$(cd "$3" && pwd); opens=$(full "$4"); oldzip=${5:+$(full "$5")}; oldpkg=${6:+$(full "$6")}
value() { sed -n "s/^$1=//p" "$synth/synth.ini" | tr -d '\r'; }
name=$(value Name); id=$(value MacId); midi=$(value Midi); [ -n "$name" ] && [ -n "$id" ] && [ -n "$midi" ] || { echo "synth.ini lacks Name, MacId or Midi"; exit 99; }
home="/Library/Application Support/$name"; vst3="/Library/Audio/Plug-Ins/VST3/$name.vst3"; into="Contents/Resources/FL/Plugins/Fruity/Generators"
a="/Applications/FL Studio.app"; b="/Applications/FL Studio 2025 (old).app"; w=$(mktemp -d); bad=0; mkdir "$w/aside"

check() { if [ "$1" = 0 ]; then echo "PASS  $2"; else echo "FAIL  $2"; bad=$((bad + 1)); fi; }
say() { printf '\n[%4d s] %s\n' "$SECONDS" "$*"; }
lim() { perl -e 'alarm shift; exec @ARGV or die' "$@"; }
aside() { for x in "$@"; do [ -e "$x" ] && sudo mv "$x" "$w/aside/$RANDOM$RANDOM"; done; }
standin() { # as much of an FL Studio as the script looks at
    sudo mkdir -p "$1/Contents/MacOS" "$1/$into/Sytrus"; echo '<plist version="1.0"><dict><key>CFBundleIdentifier</key><string>test.stand-in</string></dict></plist>' | sudo tee "$1/Contents/Info.plist" > /dev/null; echo theirs | sudo tee "$1/$into/Sytrus/Sytrus_x64.dylib" > /dev/null; }
install() { lim 240 sudo installer -pkg "$1" -target / "${@:2}" > "$w/install.log" 2>&1; local c=$?; [ $c = 0 ] || tail -5 "$w/install.log"; return $c; }
without() { # a file that leaves choices out, for the installer command
    { echo '<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><array>'; for c in "$@"; do echo "<dict><key>choiceIdentifier</key><string>$c</string><key>choiceAttribute</key><string>selected</string><key>attributeSetting</key><integer>0</integer></dict>"; done; echo '</array></plist>'; } > "$w/choices.xml"; }
uninstall() { "$home/Uninstall $name.command" --yes > "$w/uninstall.log" 2>&1; }
sums() { (cd "$1" 2> /dev/null && find . -type f -print0 | xargs -0 shasum -a 256 | sed "s|  \./|  $2/|"); }
wanted() { # every file that must be in place, with its SHA-256:  wanted <fl yes/no> <vst3 yes/no> <FL Studio...>
    local fl=$1 v=$2; shift 2
    if [ "$fl" = yes ]; then sums "$files/FL Studio/$name" "$home/FL Studio/$name"; for s in "$@"; do sums "$files/FL Studio/$name" "$s/$into/$name"; done; fi
    [ "$v" = yes ] && sums "$files/VST3/$name.vst3" "$vst3"; sums "$files/$midi" "$home/$midi"
    (cd "$files" && find . -maxdepth 1 -type f ! -name 'READ ME.txt' ! -name '.*' -print0 | xargs -0 shasum -a 256 | sed "s|  \./|  $home/|"); }
present() { { sums "$home" "$home"; sums "$vst3" "$vst3"; for s in "$a" "$b"; do sums "$s/$into/$name" "$s/$into/$name"; done; } | grep -v "\.command$"; }
same() { # what is in our places is exactly that; files that are not ours have "not ours" in their names
    local t=$1; shift; wanted "$@" | sort > "$w/wanted"; present | grep -v "(not ours)" | sort > "$w/present"; diff "$w/wanted" "$w/present" > "$w/diff"; check $? "$t: $(wc -l < "$w/wanted" | xargs) files in place, byte for byte as built"; head -4 "$w/diff"; }
mine() { find "$HOME/Documents/$name" -type f -exec shasum -a 256 {} \; | sort; defaults read "$id.test"; }
records() { pkgutil --pkgs | grep "^$id\."; }
gone() { [ ! -e "$home" ] && [ ! -e "$vst3" ] && [ ! -e "$a/$into/$name" ] && [ ! -e "$b/$into/$name" ] && [ -z "$(records)" ]; check $? "$1: our files, folders and records are gone"; }
fresh() { aside "$home" "$vst3" "$a" "$b"; for p in $(records); do sudo pkgutil --forget "$p" > /dev/null; done; for s in "$@"; do standin "$s"; done; }

sw_vers -productVersion; uname -m; mkdir -p "$HOME/Documents/$name/Presets"; echo "made by the user" > "$HOME/Documents/$name/Presets/Mine.txt"; defaults write "$id.test" Mine "made by the user"; before=$(mine)
down="$HOME/Downloads/unpacked $$"; mkdir -p "$down"; cp -R "$files/VST3/$name.vst3" "$down/"; echo "an older one" > "$down/$name.vst3/Contents/Older.txt"; stray=$(sums "$down" .)
/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$down/$name.vst3"; mdimport "$down/$name.vst3" 2> /dev/null # so that macOS knows of it, as of one that a user has downloaded

say "A fresh install with two FL Studios, from a package that was downloaded"
fresh "$a" "$b"; cp "$pkg" "$w/downloaded.pkg"; xattr -w com.apple.quarantine "0081;$(printf %x "$(date +%s)");Safari;" "$w/downloaded.pkg"
install "$w/downloaded.pkg"; check $? "it says it is done"; same "both FL Studios, VST3 and the rest" yes yes "$a" "$b"
[ "$(sums "$down" .)" = "$stray" ]; check $? "a stray copy of the VST3 in Downloads was left alone"
codesign --verify --deep --strict "$vst3"; check $? "macOS finds the VST3's signature whole"
[ -z "$(xattr -r "$home" "$vst3" "$a/$into/$name" 2> /dev/null | grep quarantine)" ]; check $? "no file carries the mark of a download, so nothing has to be done before it opens"
[ "$(mine)" = "$before" ]; check $? "the user's own files and settings are as they were"
[ "$(stat -f '%Su:%Sg %Lp' "$vst3")" = "root:wheel 755" ] && [ -x "$home/Add to FL Studio.command" ] && [ -x "$home/Uninstall $name.command" ]; check $? "owned by the system, readable by all, and the two scripts can be run"
"$opens" "$a/$into/$name/"*.dylib "$vst3"; check $? "the installed plugins open"

say "Add to FL Studio, after an update has replaced FL Studio"
aside "$a"; standin "$a"; "$home/Add to FL Studio.command" | sed 's/^/      /'; same "the plugin is back in it" yes yes "$a" "$b"

say "An update over an older package, with a file of the user's in the MIDI folder"
older="$w/older"; cp -R "$files" "$older"; echo old > "$older/$midi/Renamed since.mid"; for f in "$older/FL Studio/$name/"*.dylib; do echo old >> "$f"; done
fresh "$a" "$b"; "$here/build.sh" "$synth" 0.9 "$older" "$w" > /dev/null; install "$w/$name-0.9-Mac.pkg"; check $? "the older one installs"; [ -e "$home/$midi/Renamed since.mid" ]; check $? "with a MIDI file that the new one does not have"
echo "not ours" | sudo tee "$home/$midi/My song (not ours).mid" > /dev/null; install "$pkg"; check $? "the new one installs over it"; same "the new files and none of the old" yes yes "$a" "$b"
[ -e "$home/$midi/My song (not ours).mid" ]; check $? "and the user's file is still there"

say "With another synth beside it"
o="$w/other"; mkdir -p "$o/files/FL Studio/Other Synth" "$o/files/VST3/Other Synth.vst3/Contents" "$o/files/Other MIDI"; for f in "FL Studio/Other Synth/Other_x64.dylib" "VST3/Other Synth.vst3/Contents/Other" "Other MIDI/One.mid" LICENSE; do echo "the other synth" > "$o/files/$f"; done
cp "$files/VST3/$name.vst3/Contents/Info.plist" "$o/files/VST3/Other Synth.vst3/Contents/"; cp "$synth/mac-background.png" "$o/"; printf 'Name=Other Synth\nMacId=test.othersynth.pkg\nMidi=Other MIDI\n' > "$o/synth.ini"
others() { sums "/Library/Application Support/Other Synth" 1; sums "/Library/Audio/Plug-Ins/VST3/Other Synth.vst3" 2; sums "$a/$into/Other Synth" 3; pkgutil --pkgs | grep othersynth; }
"$here/build.sh" "$o" 1.0 "$o/files" "$w" > /dev/null; install "$w/Other Synth-1.0-Mac.pkg"; check $? "the other synth installs"; theirs=$(others); n=$(echo "$theirs" | wc -l | xargs); [ "$n" -ge 11 ]; check $? "and is all there ($n entries)"

say "Removal"
echo "not ours" | sudo tee "$a/$into/$name/My notes (not ours).txt" "$home/My notes (not ours).txt" > /dev/null; uninstall; sed 's/^/      /' "$w/uninstall.log"
present > "$w/left"; [ "$(wc -l < "$w/left" | xargs)" = 3 ] && ! grep -qv "(not ours)" "$w/left"; check $? "nothing of ours is left, and the three files that are not ours are"
[ ! -e "$vst3" ] && [ ! -e "$b/$into/$name" ] && [ -e "$a/$into/Sytrus/Sytrus_x64.dylib" ] && [ -d /Library/Audio/Plug-Ins/VST3 ] && [ -z "$(records)" ]; check $? "FL Studio's own files stay, and the Mac's records of the package are gone"
[ "$(others)" = "$theirs" ]; check $? "the other synth is untouched"; [ "$(mine)" = "$before" ]; check $? "the user's own files and settings are as they were"
aside "$home" "$a/$into/$name"; install "$pkg"; "/Library/Application Support/Other Synth/Uninstall Other Synth.command" --yes > /dev/null; check $? "the other synth goes"; same "and this one stays" yes yes "$a" "$b"; uninstall; check $? "then this one goes too"; gone "after it"

say "No FL Studio, each choice left out, and a copy that is refused"
fresh; install "$pkg"; check $? "without FL Studio it says it is done"; same "all but the copies in FL Studio" yes yes; uninstall; gone "removed"
fresh "$a"; without fl; install "$pkg" -applyChoiceChangesXML "$w/choices.xml"; same "no FL Studio plugin" no yes; uninstall; gone "removed"; without vst3; install "$pkg" -applyChoiceChangesXML "$w/choices.xml"; same "no VST3" yes no "$a"; uninstall; gone "removed"
sudo chflags uchg "$a/$into"; install "$pkg"; check $? "when macOS refuses the copy into FL Studio it still says it is done"; same "and all the rest is there" yes yes; "$home/Add to FL Studio.command" > "$w/add.log" 2>&1; [ $? != 0 ] && grep -q "macOS did not let this change $a" "$w/add.log"; check $? "Add to FL Studio says so: $(tail -1 "$w/add.log")"
sudo chflags nouchg "$a/$into"; "$home/Add to FL Studio.command" > /dev/null; same "and copies it once it may" yes yes "$a"; uninstall; gone "removed"

if [ -n "$oldzip" ]; then say "Over $(basename "$oldzip"), copied in by hand"
    fresh "$a" "$b"; unzip -q "$oldzip" -d "$w/old"; for s in "$a" "$b"; do sudo cp -R "$w/old/FL Studio/$name" "$s/$into/"; done; sudo mkdir -p "$(dirname "$vst3")"; sudo cp -R "$w/old/VST3/$name.vst3" "$(dirname "$vst3")/"
    install "$pkg"; check $? "it says it is done"; same "the new files and none of the old" yes yes "$a" "$b"; codesign --verify --deep --strict "$vst3"; check $? "the VST3's signature is whole"; uninstall; gone "removed"; fi
if [ -n "$oldpkg" ]; then say "Over $(basename "$oldpkg")"; fresh "$a" "$b"; install "$oldpkg"; check $? "the last version installs"; install "$pkg"; check $? "and this one over it"; same "the new files and none of the old" yes yes "$a" "$b"; uninstall; gone "removed"; fi
[ "$(mine)" = "$before" ]; check $? "after all of it the user's own files and settings are as they were"; [ "$(sums "$down" .)" = "$stray" ]; check $? "and so is the stray copy"
fresh; say "$bad failed"; exit $bad
