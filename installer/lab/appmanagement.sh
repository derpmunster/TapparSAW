#!/bin/bash
# A trial, not a test: what macOS lets a package's script and a .command file do inside another maker's app (App Management, macOS 13 and later).
# Runs on GitHub's Macs with an app that is signed, notarized and has been opened once, as FL Studio is on a user's Mac.
#   appmanagement.sh installer | terminal | fresh
# Pictures of the screen go into the log as base64, between @@IMG and @@END. Nothing may wait for ever: every step has a time limit.
A=/Applications/Firefox.app; W=$(mktemp -d); cd "$W" || exit 1
say() { echo; echo "######## $(date +%T) $*"; }
lim() { perl -e 'alarm shift; exec @ARGV or die' "$@"; }  # lim <seconds> <command...>
pic() { lim 10 screencapture -x "$W/p.png" && sips -Z "${2:-1000}" -s format jpeg -s formatOptions 45 "$W/p.png" --out "$W/p.jpg" > /dev/null && { echo "@@IMG $1"; base64 -i "$W/p.jpg"; echo "@@END"; }; }
press() { lim 25 osascript - "$1" <<'S' 2>&1
on run argv
  tell application "System Events" to tell process (item 1 of argv)
    set out to ""
    repeat with w in windows
      try
        set out to out & "[" & (name of w as text) & "] "
      end try
      try
        set out to out & (name of every button of w as text)
      end try
      repeat with n in {"Allow", "OK", "Open", "Install", "Install Software", "Continue", "Agree"}
        try
          if exists (button (n as text) of sheet 1 of w) then
            click button (n as text) of sheet 1 of w
            return out & " -> pressed " & n & " on the sheet"
          end if
        end try
        try
          if exists (button (n as text) of w) then
            if enabled of button (n as text) of w then
              click button (n as text) of w
              return out & " -> pressed " & n
            end if
          end if
        end try
      end repeat
    end repeat
    return out & " -> nothing to press"
  end tell
end run
S
}
privacy() { echo "-- what the privacy service said"; lim 60 sudo log show --start "$1" --style compact --predicate 'process == "tccd" AND eventMessage CONTAINS "AppBundles"' 2>/dev/null | cut -c1-420 | tail -20
    lim 60 sudo log show --start "$1" --style compact --predicate '(process == "kernel" OR process == "syspolicyd") AND eventMessage CONTAINS "Firefox"' 2>/dev/null | cut -c1-300 | tail -12; }
now() { date "+%Y-%m-%d %H:%M:%S"; }

say "the machine"; sw_vers; csrutil status; codesign -dv "$A" 2>&1 | grep -E "flags|Team"
if [ "$1" != fresh ]; then
    say "the app, opened once"; sudo xattr -dr com.apple.quarantine "$A"; lim 30 open "$A"; sleep 12; pic firefox-open 700; pkill -x firefox; sleep 2; xattr -l "$A" | cut -c1-80; spctl -a -vv "$A" 2>&1 | head -2
fi

case "$1" in
installer)
    say "the package"
    mkdir root scripts; echo hello > root/hello.txt
    cat > scripts/postinstall <<'P'
#!/bin/bash
exec >> /tmp/lab-post.log 2>&1
echo "=== postinstall as $(id -un), parent $(ps -o comm= -p $PPID), CLIENT ${COMMAND_LINE_INSTALL:-window}"
d="/Applications/Firefox.app/Contents/Resources/lab-$RANDOM"
mkdir "$d" && echo "mkdir ok"; cp "/Library/Application Support/TapparSAW Lab/hello.txt" "$d/" && echo "cp ok"; ls -la "$d"
exit 0
P
    chmod +x scripts/postinstall
    pkgbuild --quiet --root root --identifier com.tapparsaw.lab --version 1 --install-location "/Library/Application Support/TapparSAW Lab" --scripts scripts c.pkg && productbuild --quiet --package c.pkg lab.pkg && ls -la lab.pkg
    say "the Installer app, as a user runs it"
    for r in system.install.root.user system.install.root.admin system.install.software system.install.software.iap; do lim 10 sudo security authorizationdb write "$r" allow 2>&1 | tail -1; done # no password window: there is nobody to type it
    sudo rm -f /tmp/lab-post.log; SINCE=$(now); lim 30 open -a Installer lab.pkg; sleep 5; pic installer-0 700
    for i in 1 2 3 4 5 6 7 8 9; do echo "step $i: $(press Installer)"; sleep 3; [ "$i" -ge 3 ] && pic "installer-$i" 800; ps -axo comm | grep -iE "UserNotificationCenter|SecurityAgent|CoreServicesUIAgent" | sort -u | tr '\n' ' '; echo; [ -f /tmp/lab-post.log ] && [ "$i" -ge 6 ] && break; done
    cat /tmp/lab-post.log; ls "$A/Contents/Resources" | grep lab; privacy "$SINCE"
    say "the installer command, from this machine's own shell (it holds Full Disk Access here, a user's does not)"
    sudo rm -f /tmp/lab-post.log; lim 60 sudo installer -pkg lab.pkg -target / ; cat /tmp/lab-post.log; ls "$A/Contents/Resources" | grep lab ;;
terminal)
    say "a .command file in Terminal, which has no special rights on a user's Mac"
    lim 20 tccutil reset All com.apple.Terminal; lim 20 sudo tccutil reset All com.apple.Terminal
    cat > "Add.command" <<'C'
#!/bin/bash
echo "=== .command as $(id -un)" > /tmp/lab-cmd.log
d="/Applications/Firefox.app/Contents/Resources/lab-cmd-$RANDOM"
{ sudo mkdir "$d" && echo "mkdir ok"; echo hello | sudo tee "$d/hello.txt" > /dev/null && echo "write ok"; ls -la "$d"; echo done; } >> /tmp/lab-cmd.log 2>&1
cat /tmp/lab-cmd.log
C
    chmod +x Add.command; SINCE=$(now); lim 30 open -a Terminal Add.command; sleep 10; pic command-1; sleep 4; pic command-2; cat /tmp/lab-cmd.log; privacy "$SINCE"
    say "the same for Finder, which copies with a password"
    SINCE=$(now); echo hello > /tmp/lab-finder.txt
    lim 40 osascript -e 'tell application "Finder" to duplicate (POSIX file "/tmp/lab-finder.txt" as alias) to (POSIX file "/Applications/Firefox.app/Contents/Resources" as alias)' 2>&1; pic finder 800; ls "$A/Contents/Resources" | grep lab; privacy "$SINCE" ;;
fresh)
    say "an app that was changed before it was ever opened: does it still open"
    curl -sSL -m 120 -o ff.dmg "https://download.mozilla.org/?product=firefox-latest-ssl&os=osx&lang=en-US" && lim 60 hdiutil attach -quiet -nobrowse -mountpoint "$W/m" ff.dmg && for k in "Fresh Plain" "Fresh Changed"; do sudo cp -R "$W/m/Firefox.app" "/Applications/$k.app"; done; lim 30 hdiutil detach -quiet "$W/m"
    sudo mkdir "/Applications/Fresh Changed.app/Contents/Resources/lab" && echo hello | sudo tee "/Applications/Fresh Changed.app/Contents/Resources/lab/hello.txt"
    for q in no yes; do for k in "Fresh Plain" "Fresh Changed"; do
        [ $q = yes ] && sudo xattr -w com.apple.quarantine "0081;$(printf %x "$(date +%s)");Safari;$(uuidgen)" "/Applications/$k.app"
        pkill -x firefox; sleep 1; echo "== $(date +%T) $k, quarantined $q: $(lim 60 codesign --verify --deep --strict "/Applications/$k.app" 2>&1 | head -2 | tr '\n' ' ')"; lim 60 spctl -a -vv "/Applications/$k.app" 2>&1 | head -2
        lim 14 open "/Applications/$k.app" 2>&1 | head -2; sleep 5; pgrep -lf "/Applications/$k.app/Contents/MacOS/firefox" | head -1 || echo "not running"; pic "fresh-$(echo "$k" | tr ' ' '-')-$q" 800
        [ $q = yes ] && { echo "$(press CoreServicesUIAgent)"; sleep 7; pgrep -lf "/Applications/$k.app/Contents/MacOS/firefox" | head -1 || echo "still not running"; pic "fresh-$(echo "$k" | tr ' ' '-')-$q-2" 800; }
    done; done ;;
esac
say "end"; exit 0
