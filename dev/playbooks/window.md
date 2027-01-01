# The window

Read this to change controls, layout, colors or texts in `ui/`. `ui/Panel.cpp` is the whole window for all versions; `ui/PlatformWin.cpp` and `ui/PlatformMac.mm` are the thin layer under it, with counterparts in NiilBongo ([carry-over.md](carry-over.md)).

## A new control

1. `layout()` places everything; the tall Synth page has places of its own in `synthPage()`. **Two heights:** 902 units with the preset list, 672 without. A control needs a place in both.
2. The look (`ui/Skins.h`, reasons in `dev/HISTORY.md`, "1.13: the window's look"): no boxes round groups, no shadows, gradients or rounded corners; margins 16, step 4; three columns of 352. No page mixes a color of its own.
3. The rules of the layout review (owner, 2026-12-28):
   - The blue saw tooth (`tooth()`) means "at work": tabs, LFOs, effects. Nothing else uses it.
   - What makes no sound now is drawn quiet and still turns: add it to `idle()`, `silent()` or `lfoWorks()`.
   - Orange is a value the player set or a thing they chose.
   - A box that opens a list has an arrow; one without steps or switches at once.
   - A click never changes a value by accident: names and numbers beside a bar do nothing.
4. `ui/Hints.h`: a line of US English for the bar at the bottom.
5. A handler calls `snapshot()` before it changes something: that is the Undo step. Afterwards `settled()` takes the step away again if nothing changed. What a reopened window should know belongs into `Kept`.

The owner has turned down one Sound page for Synth, Unison and Morph, and New sound inside the Browser. Simple beats clever: no feature for its own sake.

**Never recreate the Tappara hockey club's logo**, not in the window, pictures, guide or code. Colors and general design elements only (owner). The name at the top left is `ui/Wordmark.h`, drawn shapes of our own.

## Drawing

The window draws again only what changed (`changed()`, `hurt()`, `inDamage()`, `draw()`):

- Whatever reaches over its own box asks for the bigger one and tests with the same: `reach()` for controls, `hoverBox()` for what lights up.
- Note what is on the screen before you draw it.
- Windows: only `WM_PAINT` makes a new picture, never `resize()`. A Mac lets nothing through outside the part it asked for.
- A window nobody sees is never drawn: collect nothing for it without an end.

## Menus, boxes, keys

- `popup()`, `askOpen()`, `askSave()` and `message()` run a loop of their own, and the host may close the window meanwhile. They throw `PanelGone` then. Only the outermost handler in `ui/Platform*` catches it. **Never catch it on its way out**, and let no destructor on that way touch the panel.
- The computer's keys belong to the host. A value box or search box borrows them and gives them back (`searchBlur()`, first in `onDown()`). No page takes them by opening. A key without use here goes back to the host (`onKey()` returns false).
- On a Mac open a box with `makeFirstResponder:` alone; `selectText:` after it ends the typing. Objective-C classes need a name for each plugin (`TAPPARSAW_VIEW`), or two loaded plugins share one.
- Whatever goes in whole steps adds up the small parts that touchpads send (`notches()`).

## Check

| After a change to | Run | Expect |
| --- | --- | --- |
| words, controls | `bash dev/fuzz/window.sh` (no screen, half a minute on four cores) | every line ends in "0 failed" |
| drawing | `bash dev/fuzz/paint.sh` | the same |
| anything | `bash dev/fltest.sh "0 1 2"`, `bash dev/mactest.sh` | 0 failed; pictures in `/tmp/b/n<look>_*.png` |
| many things at once | `bash dev/fuzz/run.sh`, `bash dev/fuzz/threads.sh` | "0 failed", "0 warnings" |
| the layout | `bash dev/pictures/review.sh <folder>`; `bash dev/fuzz/inventory.sh > list.tsv` before and after | every control still there |

The tests click on places. When a control moves, so do the clicks in `tests/FakeHost.cpp` and `tests/MacPanelTest.mm`. If the first oscillator, the filter, the wordmark or the Synth tab moves, the release's videos need `PART` and `MARK` in `tools/video.py` and the click in `tools/film.cpp` too.

`fuzz/window.sh` measures words with Off and, for the six knobs, every instrument; it does not look at the organ's drawbars.

## A complete answer or change also covers

- FL, VST3 and app; Windows and Mac; tall and low window; three looks; 100 and 150 %; the keyboard shown and hidden.
- Drag, wheel, touchpad, double click, Ctrl and Alt clicks, typing a value, the host's right-click menu, Undo and Redo.
- An older project, a sound in which the control does nothing, automation that moves it, the window closed and opened again.
- Clicks in tests and in the video; the guide's text and pictures; release notes.
- Real Windows and Mac pictures from GitHub, and a shared file in `ui/` for NiilBongo.
