#!/bin/bash
# In the programs named here freed memory is marked (FEEEFEEE) and new memory too (BAADF00D), so that a test falls over when something is used after its end or before its start, as it may on a real Windows.
# Without it Wine leaves both as they were: the window test used a stream it had given back, passed here and crashed at GitHub (2026-12-24). bash dev/mark.sh <program.exe> ..., with WHOME and WDISPLAY as for dev/w.sh. Once for each Wine home is enough
home=${WHOME:-$HOME} new=$(mktemp --suffix=.reg); echo "Windows Registry Editor Version 5.00" > "$new"; n=0
for e in "$@"; do grep -q "Image File Execution Options.*${e%.exe}\.exe\]" "$home/.wine/system.reg" 2> /dev/null && continue
    n=$((n + 1)); printf '\r\n[HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\%s]\r\n"GlobalFlag"=dword:00000070\r\n' "$e" >> "$new"; done
[ $n = 0 ] || bash "$(dirname "$0")/w.sh" regedit /S "Z:$(echo "$new" | tr / '\\')" > /dev/null 2>&1 < /dev/null; rm -f "$new"
