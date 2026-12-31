# The installers

The scripts are the same as in NiilBongo's repository, which left this one on 2026-12-31, and take what belongs to one synth from its own folder. Each release carries a Windows installer, a Mac installer and the two zips, and all four hold the same plugin files. A release build that cannot make and test both installers stops.

Change these files in a commit of their own that touches nothing else, so that NiilBongo's repository can take it over (`git format-patch`, then `git am -3`; see `dev/playbooks/carry-over.md`). What belongs to one synth is in that synth's folder and in its build steps.

| Here | What |
| --- | --- |
| `windows/setup.iss` | The Windows installer (Inno Setup 6.7.1, which is on GitHub's Windows machines) |
| `windows/test.ps1` | Installs, updates and removes it for real on a GitHub machine, into stand-in FL Studios |
| `windows/pictures.ps1` | A picture of every page, at any screen scale, and a count of the clicks |
| `mac/build.sh` and the files beside it | The Mac package, its pages, and the two scripts that go along: `Add to FL Studio` and `Uninstall` |
| `mac/test.sh`, `mac/pictures.sh` | The same tests and pictures on a Mac, in light and in dark |
| `last.sh` | Fetches the last published version, for the tests that update from it |

## What a synth gives

A folder of its own with `synth.ini`, which names the synth and its IDs, and its pictures: `wizard-*.png` (Windows, the left side of the last page, seven sizes from 202 x 386 to 534 x 1022), `corner-*.png` (Windows, the icon at the top right, seven sizes from 58 to 159) and `mac-background.png` (Mac, the lower left corner, with clear ground, twice the pixels).

    [Synth]
    Name=...        as in its folders and files
    AppId=...       Windows knows an installed version by it. Never changes
    MacId=...       the same on a Mac. Never changes
    Midi=...        the name of the MIDI folder
    Icon=...        an .ico file, from this folder
    [Windows]
    Style=...       Inno Setup's WizardStyle
    Ground=...      the window's color, or nothing

Its build gathers one folder for each system, packs the zip from it and hands the same folder to the installer: `FL Studio/<Name>/`, `VST3/<Name>.vst3/`, on Windows `Standalone/<Name>.exe`, the MIDI folder, and at the top the guide and the licenses. A `READ ME.txt` is for the zip only.

## What goes where

| | Windows | Mac |
| --- | --- | --- |
| FL Studio plugin | `Plugins\Fruity\Generators\<Name>` in every FL Studio that is ticked | the same folder inside every FL Studio in Applications, and a master copy in `/Library/Application Support/<Name>` |
| VST3 | `C:\Program Files\Common Files\VST3` | `/Library/Audio/Plug-Ins/VST3` |
| App | `C:\Program Files\<Name>` | |
| Guide, MIDI files, licenses | `C:\Program Files\<Name>` | `/Library/Application Support/<Name>` |

Neither ever touches what the user made (`Documents`, `%APPDATA%`, the registry's current user, the Mac's preferences), and neither closes a program. Removal takes only files that the installer put there.

## Silent use on Windows

    Setup.exe /VERYSILENT /SUPPRESSMSGBOXES /COMPONENTS="fl,vst3,app" /TASKS="desktopicon" /FL="C:\one FL Studio|D:\another" /LOG="setup.log"

Every option may be left out: then it installs what was chosen the last time, or everything. Exit code 0 means done, 7 that nothing was changed because a file is in use or a folder has no FL Studio. The log says which.

## Signing

Nothing is signed: there is no certificate. The builds look for one in GitHub's secrets (`WINDOWS_CERTIFICATE`, `MAC_CERTIFICATE`), say so when there is none, and stop when there is, because the signing itself has to be written and tried with the real thing. It belongs in these places: the plugin files before the zips are packed, so that zips and installers stay the same; on Windows Inno Setup's `SignTool` with `SignedUninstaller`, then the finished Setup; on the Mac `productbuild --sign`, then Apple's notary service and `stapler`.

## macOS and other makers' apps

FL Studio on the Mac loads its own kind of plugin only from inside the app. Since macOS 13 a Mac may refuse to let one maker's program change another's app (App Management). So the package carries a master copy, tries to put it into FL Studio, and is done either way. `Add to FL Studio` tries again, and when macOS refuses it opens both folders in the Finder, which may copy.
