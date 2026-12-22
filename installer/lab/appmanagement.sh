#!/bin/bash
# A trial, not a test: what macOS lets a package's script and a .command file do inside another maker's app (App Management, macOS 13 and later).
# Runs on GitHub's Macs with an app that is signed, notarized and has been opened once, as FL Studio is on a user's Mac.
# Pictures of the screen go into the log as base64, between @@IMG and @@END.
A=/Applications/Firefox.app; W=$(mktemp -d); cd "$W" || exit 1
say() { echo; echo "######## $*"; }
pic() { screencapture -x "$W/p.png" && sips -Z "${2:-1000}" -s format jpeg -s formatOptions 45 "$W/p.png" --out "$W/p.jpg" > /dev/null && { echo "@@IMG $1"; base64 -i "$W/p.jpg"; echo "@@END"; }; }
say "the machine"; sw_vers; uname -m; csrutil status; id
T="/Library/Application Support/com.apple.TCC/TCC.db"
sudo sqlite3 "$T" "select service,client,auth_value from access where service like '%SystemPolicy%'"; echo --; sqlite3 "$HOME$T" "select service,client,auth_value from access where service like '%SystemPolicy%'"
say "the app"; codesign -dv "$A" 2>&1 | grep -E "Identifier|flags|Team|Authority"; spctl -a -vv "$A"; ls -ld "$A" "$A/Contents/Resources"; xattr -l "$A"
open "$A"; sleep 14; pic firefox-open 700; osascript -e 'quit app "Firefox"'; sleep 3; xattr -l "$A"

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

say "1. the installer command, from this machine's own shell (it holds Full Disk Access here, a user's does not)"
sudo rm -f /tmp/lab-post.log; sudo installer -pkg lab.pkg -target / ; cat /tmp/lab-post.log; ls "$A/Contents/Resources" | grep lab

say "2. the Installer app, as a user runs it"
for r in system.install.root.user system.install.root.admin system.install.software system.install.software.iap; do sudo security authorizationdb write "$r" allow 2>&1 | tail -1; done # no password window: there is nobody to type it
sudo rm -f /tmp/lab-post.log; SINCE=$(date "+%Y-%m-%d %H:%M:%S"); open lab.pkg; sleep 6; pic installer-0 700
press() { osascript - "$1" <<'S' 2>&1
on run argv
  tell application "System Events" to tell process (item 1 of argv)
    set out to ""
    repeat with w in windows
      set out to out & "[" & (name of w as text) & "] "
      try
        set out to out & (name of every button of w as text)
      end try
      repeat with n in {"Allow", "OK", "Install", "Install Software", "Continue", "Agree"}
        try
          if exists (button (n as text) of w) then
            if enabled of button (n as text) of w then
              click button (n as text) of w
              return out & " -> pressed " & n
            end if
          end if
        end try
        try
          if exists (button (n as text) of sheet 1 of w) then
            click button (n as text) of sheet 1 of w
            return out & " -> pressed " & n & " on the sheet"
          end if
        end try
      end repeat
    end repeat
    return out & " -> nothing to press"
  end tell
end run
S
}
for i in 1 2 3 4 5 6 7 8 9; do echo "step $i: $(press Installer)"; sleep 4; [ "$i" -ge 3 ] && pic "installer-$i" 800; ps -axo comm | grep -iE "UserNotificationCenter|SecurityAgent|CoreServicesUIAgent|universalAccessAuthWarn" | sort -u | tr '\n' ' '; echo; [ -f /tmp/lab-post.log ] && [ "$i" -ge 7 ] && break; done
cat /tmp/lab-post.log; ls "$A/Contents/Resources" | grep lab
echo "-- what the privacy service said"; sudo log show --start "$SINCE" --style compact --predicate 'process == "tccd" AND eventMessage CONTAINS "AppBundles"' 2>/dev/null | cut -c1-420 | tail -25
sudo log show --start "$SINCE" --style compact --predicate 'eventMessage CONTAINS "System Policy" AND eventMessage CONTAINS "Firefox"' 2>/dev/null | cut -c1-300 | tail -8
osascript -e 'quit app "Installer"'

say "3. a .command file in Terminal, which has no special rights on a user's Mac"
tccutil reset All com.apple.Terminal; sudo tccutil reset All com.apple.Terminal
cat > "Add.command" <<'C'
#!/bin/bash
echo "=== .command as $(id -un)" > /tmp/lab-cmd.log
d="/Applications/Firefox.app/Contents/Resources/lab-cmd-$RANDOM"
{ sudo mkdir "$d" && echo "mkdir ok"; echo hello | sudo tee "$d/hello.txt" > /dev/null && echo "write ok"; ls -la "$d"; echo done; } >> /tmp/lab-cmd.log 2>&1
cat /tmp/lab-cmd.log
C
chmod +x Add.command; SINCE=$(date "+%Y-%m-%d %H:%M:%S"); open Add.command; sleep 9; pic command-1; cat /tmp/lab-cmd.log
sudo log show --start "$SINCE" --style compact --predicate 'process == "tccd" AND eventMessage CONTAINS "AppBundles"' 2>/dev/null | cut -c1-420 | tail -12

say "4. an app that was changed before it was ever opened: does it still open"
osascript -e 'quit app "Terminal"'
curl -sSL -m 120 -o ff.dmg "https://download.mozilla.org/?product=firefox-latest-ssl&os=osx&lang=en-US" && hdiutil attach -quiet -nobrowse -mountpoint "$W/m" ff.dmg && for k in "Fresh Plain" "Fresh Changed"; do sudo cp -R "$W/m/Firefox.app" "/Applications/$k.app"; done; hdiutil detach -quiet "$W/m"
sudo mkdir "/Applications/Fresh Changed.app/Contents/Resources/lab" && echo hello | sudo tee "/Applications/Fresh Changed.app/Contents/Resources/lab/hello.txt"
for k in "Fresh Plain" "Fresh Changed"; do for q in no yes; do
    [ $q = yes ] && sudo xattr -w com.apple.quarantine "0081;$(printf %x "$(date +%s)");Safari;$(uuidgen)" "/Applications/$k.app"
    pkill -x firefox; sleep 2; echo "== $k, quarantined $q: $(codesign --verify --deep --strict "/Applications/$k.app" 2>&1 | head -2 | tr '\n' ' ')"; spctl -a -vv "/Applications/$k.app" 2>&1 | head -2
    open "/Applications/$k.app" 2>&1 | head -2; sleep 11; pgrep -lf "/Applications/$k.app/Contents/MacOS/firefox" | head -1 || echo "not running"; pic "fresh-$(echo "$k" | tr ' ' '-')-$q" 800
done; done
exit 0
