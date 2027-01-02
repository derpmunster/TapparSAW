# Decisions

What was decided, why, and what was rejected. Read the entry before you undo something that looks odd. Dates are of December 2026. **Owner** marks the owner's own word; the others were made while building.

A new decision gets the next number at the end and a line in the index. A replaced one stays, with "Superseded by" in its status, here and in the index.

| | Decision | Status |
| --- | --- | --- |
| D1 | A native FL Studio version beside VST3, without JUCE | Holds |
| D2 | Guitars, basses and pianos are models, not samples | Holds |
| D3 | What TapparSAW is: a platform for keys, guitars and synths | Superseded by D4 |
| D4 | A trance and house synth, with guitars and pianos beside it | Holds |
| D5 | A preset gets a new sound only after the owner has picked it | Holds |
| D6 | Older projects sound the same to the sample | Holds |
| D7 | A project remembers its lists, and its host's | Holds |
| D8 | Instruments of brass, woodwind and bowed strings leave the menu | Holds |
| D9 | The limiter stays as it is; presets were turned down | Holds |
| D10 | Helpers only above 6 % of a core | Holds |
| D11 | Human feel for played instruments, none for trance | Holds |
| D12 | The mod wheel brings vibrato where the filter is open | Holds |
| D13 | No acid lines among Axechops' phrases, no setting for aftertouch | Holds |
| D14 | No knob movement inside phrases | Holds |
| D15 | Ring is shown as Chime, and is 0 on real pianos | Holds |
| D16 | Cutoff also closes Morph's body | Holds |
| D17 | 1.19.0 was skipped, 1.20.0 holds it | Holds |
| D18 | Layout A with number 8 | Holds |
| D19 | Installers in every release | Holds |
| D20 | Six files in a release | Superseded by D21 |
| D21 | Eight files: the reel also as two videos | Holds |
| D22 | A reel shows the new version only | Superseded by D23 |
| D23 | A reel is a demo of the synth, not of the release | Holds |
| D24 | Agents make the reel, the owner approves it | Holds |
| D25 | The website is where people go | Holds |
| D26 | US English in everything people read | Holds |
| D27 | Learn a sound from many recordings, never from one | Holds |
| D28 | The electric grand stands on the clav's strings | Holds |
| D29 | One working branch: `tapparsaw-1.17` | Holds |
| D30 | NiilBongo has a repository of its own | Holds |
| D31 | Shared code is carried over by hand | Holds |
| D32 | FL Studio's finer automation numbers are declined | Holds |
| D33 | Grit follows the filter by a knob, not by moving the distortion | Holds |
| D34 | Chainsaw stands after the amps | Holds |

### D1. A native FL Studio version beside VST3, without JUCE
From the start. FL gives each note its own pitch, pan, volume, Mod X and Y only to native plugins. Thin wrappers of our own keep the engine free of plugin types.
Status: holds.

### D2. Guitars, basses and pianos are models, not samples
**Owner,** 21 December: "Let's not sample". Recordings are measured and never shipped.
Status: holds.

### D3. What TapparSAW is: a platform for keys, guitars and synths
**Owner,** 25 December.
Status: Superseded by D4.

### D4. A trance and house synth, with guitars and pianos beside it
**Owner,** 26 December, and on the 27th: "a workhorse synth that provides easy to use sounds for electronic music production with a great browser". Core features come before new controls. Supersedes D3.
Status: holds.

### D5. A preset gets a new sound only after the owner has picked it
**Owner,** 23 December. Drafts are text files; the listening page asks Good, Nearly or No. Before that, presets were finished by a script (`tools/finish_14.py`, Polish on every new one), which is dropped since 1.17.
Status: holds.

### D6. Older projects sound the same to the sample
Since 1.17 a change of sound is switched by flags in the state and begins when a preset is picked anew. Exception, on purpose and once: guitars, basses and acoustic pianos in 1.16, whose faults the owner had named.
Status: holds. Guard: `dev/old.sh`.

### D7. A project remembers its lists, and its host's
25 December. Replaced six functions, one for each version (`from14()` to `from116()`), by one table, `lastThen()`, and the lengths in the state. The first growth since 1.16 still needs a line there: 1.24.0 forgot it (`549b133`).
Status: holds.

### D8. Instruments of brass, woodwind and bowed strings leave the menu
**Owner,** 25 December, 1.18, after trying 1.17.0: TapparSAW is "more a keys/guitars/synths platform". 166 presets went out, synth brass, winds and strings came in their place. The models stay, because older projects play them.
Status: holds.

### D9. The limiter stays as it is; presets were turned down
23 December. A limiter that eases in let peaks of +7 dB through (`dev/LEDGER-117.md`, "Fault 1"). 86 presets became .5 to 4 dB quieter.
Status: holds.

### D10. Helpers only above 6 % of a core
24 December, measured: waking them costs all cores together more than a small chord gains.
Status: holds.

### D11. Human feel for played instruments, none for trance
**Owner,** 23 December: strong for guitars, basses and pianos, little for synth lines, exact for trance and the like. Bends, slides and vibrato stay rare in solos (21 December).
Status: holds.

### D12. The mod wheel brings vibrato where the filter is open
**Owner,** 25 December. On 71 synths and most guitars the wheel had nothing left to open. On an organ it speeds up the rotary speaker (1.25).
Status: holds.

### D13. No acid lines among Axechops' phrases, no setting for aftertouch
**Owner,** 25 December. FL links and records aftertouch by itself.
Status: holds.

### D14. No knob movement inside phrases
**Owner,** 27 December, after eight trial phrases: "they are harder to fit into projects". A small automation section was thought of instead: "let's leave that for later".
Status: holds.

### D15. Ring is shown as Chime, and is 0 on real pianos
**Owner,** 27 December. The code keeps `Ring`. House, lo-fi and effect pianos keep 100 %. A filter in its place was rejected: it takes the resonance too.
Status: holds.

### D16. Cutoff also closes Morph's body
27 and 28 December, the owner approved it by ear. The body rings behind the filter, so Cutoff did next to nothing on struck sounds. It acts only below where Cutoff stood when the sound was loaded (`Synth::home`), so loaded sounds are unchanged.
Status: holds.

### D17. 1.19.0 was skipped, 1.20.0 holds it
**Owner,** 27 December: 1.20.0 "with everything". The owner's test of the draft had led to one more change (Ballad Grand without Ring), and the branch already held the Chiptune sounds of the next version. That this was the reason is inferred. Its draft, and those of 1.10.0, 1.10.1 and 1.11.2, are still on GitHub and must never be published.
Status: holds.

### D18. Layout A with number 8
**Owner,** 28 December: the same tabs, better pages, a rebuilt Synth page in the tall window. Rejected: one Sound page for Synth, Unison and Morph; New sound inside the Browser.
Status: holds.

### D19. Installers in every release
**Owner,** 22 December. A build that cannot make and test both makes no release.
Status: holds.

### D20. Six files in a release
22 December: two installers, two zips, the reel and its timings.
Status: Superseded by D21.

### D21. Eight files: the reel also as two videos
**Owner,** 28 December. Since 1.22. The owner approves a reel as its videos. Supersedes D20.
Status: holds.

### D22. A reel shows the new version only
1.14 to 1.23. Pairs of before and after had once made the owner judge the old sound.
Status: Superseded by D23.

### D23. A reel is a demo of the synth, not of the release
**Owner,** 30 December. Modern sounds and super saws lead, one or two new ones. Reels of a release may come "once we have an audience". Supersedes D22.
Status: holds.

### D24. Agents make the reel, the owner approves it
**Owner,** 31 December, for TapparSAW and NiilBongo. Before that some notes said that the owner provides the reels.
Status: holds.

### D25. The website is where people go
**Owner,** 29 December: materials for users link to eetusalin.fi, not to GitHub; direct downloads are fine. **31 December:** READMEs too, with GitHub links only for building and source code. The reels' MP4s stay on GitHub's releases because of the site's size limit.
Status: holds.

### D26. US English in everything people read
**Owner,** 26 December. Names of parameters, saved keys and the file `Favourites.txt` keep their spelling, since hosts and users' files know them. Renamed presets are found under their old names.
Status: holds.

### D27. Learn a sound from many recordings, never from one
**Owner,** 29 December.
Status: holds.

### D28. The electric grand stands on the clav's strings
30 December. The plan was a variant inside `engine/Piano.h`. A model of its own leaves the acoustic pianos untouched. It got the knob Electric after the owner had heard "a badly modeled acoustic" in two of eight drafts.
Status: holds.

### D29. One working branch: `tapparsaw-1.17`
**Owner,** 31 December: it is the one working branch, whatever the version; `main` follows releases; pull request 1 was closed because its fix (`e88e002`) was in; no branch, tag or draft is deleted.
Status: holds.

### D30. NiilBongo has a repository of its own
31 December: `derpmunster/NiilBongo`, with its whole history. Its old branch, tags and releases stay here as an archive ([carry-over](playbooks/carry-over.md)).
Status: holds.

### D31. Shared code is carried over by hand
**Owner,** 31 December: fixes to copied code go on being carried by hand between products, and each repository has a short Relatives section.
Status: holds.

### D32. FL Studio's finer automation numbers are declined
24 December. Since version 20 FL asks each plugin (Dispatcher 50) whether it takes 0 to 2^30 in place of 0 to 65,536. We answer 0, as since 1.0: nobody hears a 65,536th of a knob's way. `207fcdd` read 2^30 by the host's version without having said yes, which would have held every automated knob at its bottom; `5bd6ce5` took it back before a release.
`own()` in `fl/TapparSAW_FL.cpp` still reads a number above 2^20 as a fine one, should one come unasked. It guesses by size, so it fails in the lowest thousandth of a fine clip: 65,536 to 2^20 is read as the knob's top. A yes would need the scale chosen by our own answer, not by size; `tests/FakeHost.cpp` already asks and sends what fits the answer. FL 12 never asks and stays at 65,536.
Status: holds. Guard: FakeHost's clip test.

### D33. Grit follows the filter by a knob, not by moving the distortion

**Owner,** 2 January 2027: "Let's not rely on presets and the modeling that may be needed." Then, by ear, Follow on all four sounds that compared it. The distortion stands behind the filter for all notes together and makes the top anew, so Cutoff could not close it. A distortion in each voice would cost that many times more and sound different in chords. So what the distortion adds goes through a low-pass that stands where the notes' filters stand, weighed by loudness (`Effects::grind()`). 0 by default: older sounds are as they were.
Status: holds.

### D34. Chainsaw stands after the amps

The list of distortions only grows at its end, so the four amps are in its middle now and are asked for by `Effects::isAmp()`. Its dry and wet are mixed without lining up the few samples of delay, because that is how the owner heard and picked it.
Status: holds.
