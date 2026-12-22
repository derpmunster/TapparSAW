#!/bin/bash
# The Mac installer, one script for every synth here. Runs on a Mac:
#   build.sh <folder with synth.ini and mac-background.png> <version> <gathered folder> <folder for the pkg>
# The gathered folder is what the Mac zip is packed from: "FL Studio/<Name>/", "VST3/<Name>.vst3", the MIDI folder, and at the top the guide and the
# licences. MAC_INSTALLER_IDENTITY, the name of a "Developer ID Installer" certificate in the keychain, signs the package; without it, it is not signed.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); synth=$(cd "$1" && pwd); version=$2; files=$(cd "$3" && pwd); mkdir -p "$4"; out=$(cd "$4" && pwd)
value() { sed -n "s/^$1=//p" "$synth/synth.ini" | tr -d '\r'; }
name=$(value Name); id=$(value MacId); midi=$(value Midi); home="/Library/Application Support/$name"; w=$(mktemp -d); trap 'rm -rf "$w"' EXIT
fill() { sed "s/@NAME@/$name/g; s/@ID@/$id/g; s/@VERSION@/$version/g" "$here/$1" > "$2"; }
mkdir -p "$w/fl/FL Studio" "$w/vst3" "$w/support" "$w/scripts" "$w/pages"

cp -R "$files/FL Studio/$name" "$w/fl/FL Studio/"; fill "Add to FL Studio.command" "$w/fl/Add to FL Studio.command"; fill postinstall "$w/scripts/postinstall"
cp -R "$files/VST3/$name.vst3" "$w/vst3/"
cp -R "$files/$midi" "$w/support/"; find "$files" -maxdepth 1 -type f ! -name 'READ ME.txt' ! -name '.*' -exec cp {} "$w/support/" \;; fill Uninstall.command "$w/support/Uninstall $name.command"
chmod 755 "$w/fl/Add to FL Studio.command" "$w/scripts/postinstall" "$w/support/Uninstall $name.command"

# A bundle always goes to its own place, never over a stray copy elsewhere, and an older one may go over a newer one
pkgbuild --quiet --analyze --root "$w/vst3" "$w/vst3.plist"
for k in BundleIsRelocatable BundleIsVersionChecked; do plutil -replace "0.$k" -bool NO "$w/vst3.plist"; done
pkgbuild --quiet --root "$w/fl" --identifier "$id.fl" --version "$version" --install-location "$home" --scripts "$w/scripts" --ownership recommended "$w/fl.pkg"
pkgbuild --quiet --root "$w/vst3" --component-plist "$w/vst3.plist" --identifier "$id.vst3" --version "$version" --install-location /Library/Audio/Plug-Ins/VST3 --ownership recommended "$w/vst3.pkg"
pkgbuild --quiet --root "$w/support" --identifier "$id.support" --version "$version" --install-location "$home" --ownership recommended "$w/support.pkg"

fill distribution.xml "$w/distribution.xml"; for p in welcome.html conclusion.html; do fill $p "$w/pages/$p"; done; cp "$synth/mac-background.png" "$w/pages/"
sign=(); if [ -n "${MAC_INSTALLER_IDENTITY:-}" ]; then sign=(--sign "$MAC_INSTALLER_IDENTITY"); else echo "Not signed: there is no MAC_INSTALLER_IDENTITY."; fi
productbuild --quiet --distribution "$w/distribution.xml" --resources "$w/pages" --package-path "$w" ${sign[@]+"${sign[@]}"} "$out/$name-$version-Mac.pkg"
ls -la "$out/$name-$version-Mac.pkg"
