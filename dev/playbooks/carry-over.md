# Shared code: carry a fix to or from a relative

Read this when you mended something another product also has, or bring in a fix from one. Code is shared **by copy**, and fixes are carried by hand (owner, 2026-12-31).

**NiilBongo**, the drum synth, was in this repository until 2026-12-31 and has its own since: `derpmunster/NiilBongo`. Left here as an archive: the branch `claude/project-thread-ecg3ys`, the tags `niilbongo-v*` and their releases. **Delete none of them:** its installer test fetches older versions from here (`installer/last.sh` there), and `tools/drums/drums.cpp` was built from `niilbongo-v1.5.0`. Nothing new for NiilBongo goes in here.

| Shared with NiilBongo | On 2026-12-31 |
| --- | --- |
| `ui/Fonts.h`, `ui/FontData.h`, `fetch_sdk.cmake`, `installer/windows/`, `installer/mac/`, `dev/buildval.sh` | The same |
| `ui/Platform.h`, `ui/MacGdi.h`, `installer/last.sh`, `installer/README.md`, `dev/w.sh`, `dev/ci.sh`, `dev/names.py`, `dev/logpics.py` | Small differences |
| `ui/PlatformWin.cpp`, `ui/PlatformMac.mm` | Really diverged: 88 and 117 lines. Here `wait()` and `PanelGone`, there dropping files out of the window and `PRODUCT_NAME` |
| `engine/`: nine headers there | An old copy, kept on purpose for old kits. Never sync them |

```sh
diff -r installer <NiilBongo checkout>/installer        # what differs today
```

| Others | What came from here |
| --- | --- |
| Jousimies, Vaskikas, Pelimanni | Their effects suite is made from `engine/Simd.h`, `Compressor.h` and `Effects.h` by their `tools/port_fx.py`, which looks for exact pieces of text. With v1.10.2 to v1.11.1 it gives exactly their files, with v1.12.0 to v1.15.0 others, and from v1.16.0 on it stops (tried 2026-12-31). So a fix is carried by hand. Their phrase player comes from `Chops.h`, `Synth.h` and `ChopMidi.h` of 1.10.1, parts of the FL wrapper from `fl/TapparSAW_FL.cpp`. Their Browser has our words and pictures, but code of its own: a changed word or picture concerns them too |
| ÄfÄX | The eleven filters of 1.4, written anew in its `Suodatin.h`, with other levels on purpose. No shared file |
| Takatalvi | In its core/src/strings/ModelledStrings.cpp: laws of the palm, the pickup, the scrape and the strokes, from `GuitarString.h`, `GuitarPickup.h` and `Guitar.h` at `238310f`. `installer/windows/`, copied on 2026-12-30: `setup.iss` is still nearly the same, so a fix here may fit there. One idea of `BassRig`, the clean bottom, in its driven bass rig, which Poljin has by way of Takatalvi |

## Steps

1. Does the other product have the fault? Names and some code differ on purpose.
2. Put the change to a shared file into a commit of its own that touches nothing else. Paths in NiilBongo are the same:

```sh
git format-patch -1 <commit> --stdout > /tmp/fix.patch
git -C <NiilBongo checkout> apply --check /tmp/fix.patch      # says what would not fit; then git am -3 /tmp/fix.patch
```

3. Run the other product's tests. Work in its repository only if your task includes it; otherwise name the fix, the commit and the products in your report to the owner.

**Don't carry `PanelGone`:** for a host that closes the window while a menu is open, NiilBongo has a guard of its own, `wait()` in its window (niilbongo/ui/DrumPanel.cpp), with a test.

**What comes from NiilBongo:** the drums under the reels are loops rendered from its v1.5.0 (`tools/drums/`). They are files, so no change there reaches them.

## A complete answer or change also covers

- Each relative by name: has the fault, does not, or not looked at.
- Whether released sounds move there: a fix to an effect needs a switch in that product too.
- What differs on purpose and stays, and NiilBongo's `engine/`, which is never synced.
- The test that guards the fix, carried along; the other product's own tests.
- The commit in both repositories, and this table if two files have parted.
