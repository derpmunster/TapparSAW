#!/bin/bash
# Fetches the last published version of a synth, so that the tests can update from it: its zip, and its installer once there has been one.
#   last.sh <how its tags begin: v or niilbongo-v> <Windows or Mac> <folder>          needs gh and its GH_TOKEN and GH_REPO
set -euo pipefail
tag=$(gh release list --exclude-drafts --exclude-pre-releases --limit 100 --json tagName --jq "[.[].tagName | select(test(\"^$1[0-9]\"))][0]")
[ -n "$tag" ] || { echo "no published version has a tag that begins with $1"; exit 1; }
gh release download "$tag" -p "*-$2.zip" -p "*-$2-Setup.exe" -p "*-$2.pkg" -D "$3" --clobber; echo "$tag:"; ls -la "$3"
