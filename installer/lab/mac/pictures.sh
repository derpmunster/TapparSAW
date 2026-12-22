#!/bin/bash
# Takes a picture of every page of a finished Mac package, in light and in dark, by opening it and pressing the buttons a user would press.
# For GitHub's machines only: it lets the Installer work without a password, and it installs the package.
#   pictures.sh <the pkg> <folder for the pictures>
[ -n "$GITHUB_ACTIONS" ] || { echo "Only for a GitHub machine: this installs things."; exit 99; }
pkg=$1; out=$2; mkdir -p "$out"; lim() { perl -e 'alarm shift; exec @ARGV or die' "$@"; }
for right in system.install.root.user system.install.root.admin system.install.software system.install.software.iap; do sudo security authorizationdb write $right allow 2> /dev/null; done
ask() { lim 30 osascript -e 'tell application "System Events" to tell process "Installer"' -e "$1" -e 'end tell' 2> /dev/null; }
has() { [ "$(ask "exists button \"$1\" of window 1")" = true ]; }

for look in light dark; do
    lim 30 osascript -e "tell application \"System Events\" to tell appearance preferences to set dark mode to $([ $look = dark ] && echo true || echo false)"
    open -a Installer "$pkg"; for i in 1 2 3 4 5 6 7 8 9; do has Continue && break; sleep 2; done; sleep 2; clicks=0
    for n in 1 2 3 4 5 6; do
        at=$(ask 'get (position of window 1) & (size of window 1)' | tr -d ' ')
        lim 20 screencapture -x -o -R "$at" "$out/mac-$look-$n.png"; echo "picture mac-$look-$n at $at, buttons: $(ask 'get name of every button of window 1')"
        if has Close; then echo "$look: $clicks clicks to the last page"; break; fi
        for b in Install Continue; do has $b && { ask "click button \"$b\" of window 1" > /dev/null; clicks=$((clicks + 1)); break; }; done
        [ $b = Install ] && for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do has Close && break; sleep 2; done; sleep 2
    done
    has Close || { echo "stopped before the last page"; lim 20 screencapture -x "$out/mac-$look-stopped.png"; bad=1; }; pkill -x Installer; sleep 2
done
exit ${bad:-0}
