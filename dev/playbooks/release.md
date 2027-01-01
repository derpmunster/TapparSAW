# Release, and what goes with it

Read this to prepare a version, or to update the guide or the reel. **A version is built as a release only when the owner asks for it ("build it"), and only the owner publishes.** The build makes a draft that nobody else sees.

## Steps

1. **Settle what is in it:** `git log v<last>..HEAD --oneline`, and [STATUS](../STATUS.md).
2. **The version number**, by hand in all of these (`python3 dev/check_docs.py` compares them all): `CMakeLists.txt`; `app/TapparSAW.rc` (four lines, two with commas); `app/TapparSAW.manifest`; `vst3/Info.plist.in` (two); `vst3/TapparSAW_VST3.cpp` (the class); the About text in `ui/Panel.cpp`. What is left of the old one:

```sh
git grep -nE '1\.25\.0|1,25,0' -- CMakeLists.txt app vst3 ui      # with the old number: 10 lines
```

3. **The reel**, for every x.y version ([below](#the-reel-and-its-videos)). A fix release x.y.1 keeps the reel of its x.y.
4. **Texts:** `dev/release-notes.md` still holds the last version's: write it anew, short (`@V@` becomes the version). `README.md` with the number of presets. `CREDITS.md` for new sources. The [guide](#the-users-guide) and its PDF.
5. **Test here**, all of [build-test.md](build-test.md), and push once without `[skip ci]`: a release build leaves out pluginval (`hosts-windows`, `hosts-mac`), so only this push runs it. Look at real Windows and Mac pictures (`inputs[look]=["pictures","mac-pictures"]`).
6. **The owner hears the reel as its two videos** and says yes.
7. **Build the draft** when the owner has asked for it:

```sh
gh api -X POST repos/derpmunster/TapparSAW/actions/workflows/build.yml/dispatches -f ref=<branch> -f 'inputs[release]=true'
bash dev/ci.sh <run id>
gh api repos/derpmunster/TapparSAW/releases --jq '.[] | select(.tag_name=="v<version>") | .assets[] | [.id, .name] | @tsv'
gh api repos/derpmunster/TapparSAW/releases/assets/<id> -H 'Accept: application/octet-stream' > <name>
```

   It takes about 25 minutes. If a reel, video, zip or installer job fails there is no draft. A second build replaces the files and notes of the draft. A version that is published is refused: the next build needs a new number. Look at `setup-mac-silicon` yourself, the draft does not wait for it.
8. **Check the draft:** eight files, whole; the plugins out of the zip in the pretend hosts here; pictures of both videos.
9. **The owner tests in FL Studio** with a private list of about 15 minutes (the owner has it). Sections 1 to 6 stay; rewrite section 7 for this version and untick all boxes. Keep its text as `dev/run-<v>/test-<v>.md`. No VST3 steps (owner, 2026-12-28).
10. **The owner publishes.** Then move `main` forward to the released commit (`git push origin <commit>:main`; never by force, `main` shows on GitHub's front page), and bring [STATUS](../STATUS.md) up to date. The website is in another repository.

## The eight files

`TapparSAW-<version>-Windows-Setup.exe`, `-Mac.pkg`, `-Windows.zip`, `-Mac.zip`, `-Demo-reel.mp3`, `-Demo-reel-timings.txt`, `-Demo-reel.mp4` and `-Short.mp4`. Installers since 1.15, videos since 1.22, both by the owner's word (2026-12-22 and 12-28). A link to a file names its version: GitHub's "latest release" here can be one of NiilBongo's old ones.

**People are sent to https://eetusalin.fi/projects/tapparsaw/, never to GitHub** (owner, 2026-12-29): in the guide, release notes, texts in the zips, installers, window, reel and its end cards. Links that download a file straight away are fine. The reels' MP4s stay on GitHub's releases because of the site's size limit (owner, 2026-12-31).

## The reel and its videos

Agents make the reel by script, the owner approves it, and nothing is released before that (owner, 2026-12-31).

1. Copy the last `tools/site_<xy>.txt` and change what plays. Its lines: `Name | page | phrase | beats | what it is | the Cutoff's way | level in dB`; `# about:` for the timings file; `# short: A, B, C` for the upright short, under a minute with 3 s of end card. Without `# short:` the video job stops.
2. In `dev/reel.sh` set `FOR` and the name inside `REEL=${2:-site_125}`; keep that form, `dev/video.sh` reads it. A release build stops while they are an older version's; other builds only warn.
3. `bash dev/reel.sh <folder>` makes the MP3 and timings. The videos: `VIDEO=$PWD/plan.json bash dev/reel.sh reel; bash dev/video.sh reel plan.json video` (Wine, ffmpeg; six minutes on four cores), or a push with `[video]` in its message.

What it must be (owner, 2026-12-29 and 12-30): **a demo of the synth, not of the release.** Super saws lead; trance, techno, house, drum and bass; one or two of the new sounds; a noise riser with a place of its own; one guitar playing a house sequence. One tempo and one key a part. No chords on mono sounds (`VMode` 1 or 2). Basses stay off the lowest keys: Bass Chase and Warehouse Reese three keys higher than in 1.25's. Never "before and after" pairs. The drums are loops of NiilBongo's in `tools/drums/`, only read here.

## The user's guide

Its source is a private online document (the owner has it); `docs/TapparSAW Users Guide.pdf` is exported from it as A4 and ships in every zip. Never edit the PDF by other means. Every new feature goes in, for Windows and for Mac. Write the text first as `dev/run-<v>/guide-<v>.md`; without access to the document, name that file in your report. Pictures: `bash dev/pictures/guide.sh <folder>` (needs `dev/buildfl.sh`, Wine), then a line there for a new page.

## The installers

[installer/README.md](../../installer/README.md) says what each script does. A build that cannot make and test both makes no release. **Never run their tests on the owner's PC:** they install and remove for real. `[pictures]` in a commit's message prints their pages into the log: look at them after a change. Nothing is signed, and nobody is ever told to turn off Smart App Control. Not tried on a real Mac: putting the plugin into FL Studio against macOS's App Management.

## A complete answer or change also covers

- The owner's three yeses: to build, to the reel, and the publishing itself.
- A project of the last release opened in the new one (`old.sh`), and an update over the last installer.
- Promises in `README.md`, release notes, guide and website text checked against the code; counts that agree.
- What moves at the same time: `main`, STATUS, INDEX, the website's repository.
- If a fault shows after publishing: a new x.y.1. A published version is never built again.
