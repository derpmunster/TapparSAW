# For the user's guide, with the next version

What the guide has to tell once the next version is built, in the words it can use. Nothing of it is in the online guide yet, which describes 1.0.14.
Everything here is the same on Windows and on the Mac.

## New in 1.1.0 (the list at the start)

In FL Studio
- **The channel's own knobs work.** Volume, Panning and Pitch of NiilBongo's channel now turn NiilBongo, by hand and by automation, as with any other instrument. In a project from an earlier version they still do nothing, so it sounds as it did; put NiilBongo on a new channel to use them.
- **Smart disable can stay on.** NiilBongo's own groove and a click on a pad sound with it too. *(Try in the real FL Studio first.)*
- **Stop without a click.** What rings when you press Stop dies away in a few milliseconds.
- **A renamed pad has its new name in the piano roll at once**, and so has a pad that you gave another note. Until now the old names stayed until you picked another kit.

The pads' knobs
- **Room and Echo work on a dry kit, too.** Every kit opens dry, and there a pad's Room and Echo (Reverb and Delay on the Pad page) did nothing, because the reverb and the echo themselves stood at zero. Now turn Room up on the snare, and the snare stands in a room while the rest of the kit stays dry. In the Room state it was the same with Echo. In a project from an earlier version it works from the moment you turn one of these knobs. Windows and Mac.
- **Pitch moves the whole pad.** The Quick page's Pitch and the Pad page's Tune moved a pad's notes and left its noise where it was, so most claps, shakers and brushes didn't change at all. Now the whole sound goes up or down, as with the tuning knobs of the Touch page. In a project from an earlier version a pad sounds as it did until you turn its knob away from 0; one that was tuned before keeps its sound, until you set it to 0 and tune it anew. Windows and Mac.
- **Swell fades in every pad.** "A slower start, so the hit fades in" was true of the analog drums and the shakers alone: skins, bells, blocks and cymbals began at once whatever the knob said. Turn Swell up (Quick page), or Attack (Sound page), and now every pad swells up to its hit, like a strike played backwards: the deep part first, the bright part last, as loud at its end as the hit was. The knock of the stick fades away with it. The knob has more room for short times, too. A kit or a project sounds as it did until you turn it. Windows and Mac.
- **A riser that is turned down has its WAV file.** Dragged out or exported, a long riser or swell on a quiet pad gave an empty file; now all of it is there.

Notes that overlap, in every host
- **A note ends only its own hit.** Draw a second crash while the first note is still down, and it rings until its own note ends. Up to 1.0.14 the first note's end cut it short. In a project from an earlier version it still does, so it sounds as it did; put NiilBongo on a new channel to have it.

The window and your host
- **Settings change without a click.** Turn a knob, type a value, press Solo, pick another kit or FX state while a sound rings: it goes over smoothly.
- **Another kit takes over cleanly.** What still rings of the last kit rings on as it was, and leaves with the new kit's first hit.
- **Automation in a VST3 host plays as you drew it.** A sweep is smooth whatever the size of the host's audio buffer, and a jump counts from its own place: the hit before it has the old setting, the hit on it the new one.
- **With song follows a VST3 host's loop exactly.** Some hosts jump back in the middle of an audio buffer; the groove now jumps with them, and no loop misses its first hits.
- **A knob turned while a VST3 host stands still is saved with the project**, also when its audio is off.
- **The pads' names in a VST3 host's piano roll.** A music program that shows the names an instrument gives its keys now shows Kick, Snare and the rest, and follows when you pick another kit or rename a pad. Windows and Mac. *(Not tried in a real host yet; REAPER and Waveform are said to show them.)*
- **A MIDI program change picks a kit in more VST3 hosts.** Some of them send none until a plugin says what its programs are for. *(Not tried in a real host yet.)*
- **The window comes back as you left it.** Close it, or look at another plugin in between, and it opens with the same pad on the same page, and Undo and Redo go on where they were. Until now every step was gone. Windows and Mac.
- **Copy a pad from one NiilBongo to another.** Copy pad in one window, Paste pad in the other's, in the same project. Layers go the same way.
- **Undo while the song plays.** Automation is no longer a step of its own: Undo and Redo take back what you did in the window, and leave the knobs that the song moves where it has them. The tuning knobs on the Touch page are steps of their own now.
- **After typing, the keys belong to your music program again.** Type a value or a name, and the space bar plays and stops the song at once, without a click on the host first. Windows and Mac.
- **All open windows match.** With several NiilBongos open, a look or a window size picked in one is taken over by the others at once.
- **A controller's panic button** (MIDI's "all sound off") stops everything that NiilBongo plays, its own groove too, in FL Studio and in the standalone app. FL Studio's hint bar names the kit that a controller's buttons pick.
- **Knobs that turn the way FL Studio's own do.** Hold Ctrl and drag for fine steps, as with Shift (on a Mac Command or Shift). Alt+click (Option+click on a Mac) or the middle mouse button sets a knob back, as a double-click does. Ctrl+click still opens a box to type in. Press or let go of Shift in the middle of a drag, and the knob goes on from where it is; until now it jumped.
- **The line at the bottom speaks of every button**, also of the arrows beside the kit's name, the tabs, Mute, Solo and Layer on.
- **Knobs with steps go one step at a time**, however many they have: Model, Note, Output, Filter and the rest.
- **Two fingers on a touchpad turn them too.** Scroll over a knob with steps, and it moves on by one for each notch, however slowly you scroll.
- **The wheel on a Mac.** Up turns a knob up now, also with "natural" scrolling, which is on from the start on a Mac. Hold Shift for fine steps, and a knob stays where your fingers leave it on the trackpad.
- **Your own kits and sounds stay yours.** Save a kit or a sound under a name that another one has, and NiilBongo asks: replace it, keep both, or press Esc for neither. A kit, category or sound that you drop on the window goes beside your own, with a number behind its name. Until now the older one was replaced without a word. Only the very kit that you opened from a file is saved over it without a question, so a kit that a project brought along never takes the place of yours.
- **Kits from a newer NiilBongo.** A kit or a sound that a friend made with a later version opens: what your version doesn't have stays silent, and a message says so.
- **Saving over a kit is safe.** The old file stays until the new one is written whole, also when the disk is full.
- **A right click elsewhere ends typing**, as a click does, and the name goes to its own pad.
- **The same sound at every sample rate.** At 88.2, 96 and 192 kHz the snares, claps and shakers were softer and the toms louder than at 44.1 and 48 kHz. New projects sound alike at all of them. A project from an earlier version keeps the sound it had; pick its kit again to have the new one. Windows and Mac.
- **Long echoes come, however short the hit.** With an echo of more than half a second (a quarter note at 60 BPM, a half note at 120), a single short hit lost its repeats when nothing else sounded. Now they come, and a pad that you drag out or export as a WAV file holds them, too, in your song's tempo (until now the echo in such a file always went at 120 BPM). A project from an earlier version stays as it was; pick its kit again to have it. Windows and Mac.
- **Another kit has its own space from the first hit on.** After a pause, the first hits with another kit or FX state were still in the last one's room.
- **Humanize and Ghost notes can move with the song.** Automate one of them while a groove plays, and no hit is left out or played twice; until now a few of them were, now and then the first kick of a bar.
- **A lighter synth.** NiilBongo takes about half the processor time it did, with the same sound to the last bit.
- **The standalone app finds its sound output again** (Windows). When another program has the output for itself, NiilBongo plays again within two seconds after it is free.
- **The Alt key in the standalone app** (Windows) no longer swallows the next note that you play on the computer's keyboard.
- **It finds a MIDI keyboard again, too** (Windows): one that you pull out and put back at once, and one that slept with the computer. *(Not tried with a real keyboard yet.)*

## A new part after "In a VST3 host" of "Pads on their own mixer tracks or outputs"

**The channel's knobs in FL Studio**
Volume and Panning turn the whole kit, on every mixer track that its pads play on, so the balance between the drums stays as it is. Pitch tunes every hit that follows, by as much as the knob shows; what rings already keeps its note. At rest, the knobs change nothing.

## In "Pads on their own mixer tracks or outputs", at the end of "In FL Studio"

The number counts tracks, so it doesn't follow a track that moves. When you add, delete or move mixer tracks between the channel's own track and a pad's, look at the pads' tracks again. *(Try in the real FL Studio first, also whether FL Studio 2026.2 keeps the tracks of the VST3 version in place.)*

## In "Kits and sounds of your own", after "Save kit as... asks for a name and puts the kit under My kits"

If another kit has that name, a small menu asks: Replace it, Keep both (the new one gets a number, House (2)), or Esc for neither. The kit that plays is saved over its own file without asking. Sounds work the same way.

After "You can also drop a kit file on the window: it is added to My kits and opened": If you have another kit of that name, the new one gets a number behind its name and yours stays as it is.

At the end of the same part: A kit that was made with a newer version of NiilBongo can hold sounds that yours doesn't have. They stay silent and a message says so; the rest of the kit plays. Get the newest version to hear them.

## In "The window", instead of "Drag a knob up or down. Hold Shift for fine steps." and "Double-click a knob to put it back to its default."

- Drag a knob up or down. Hold Shift or Ctrl for fine steps, on a Mac Shift or Command.
- The mouse wheel, or two fingers on a touchpad, turns the knob under the mouse, with the same keys in fine steps. *(It always did on Windows with Shift; the guide never said so.)*
- Double-click a knob to put it back to its default. Alt+click (Option+click on a Mac) and the middle mouse button do the same.

## A sentence to put right, at the end of "The Pad page"

Now: "Each pad is mono and sits in the stereo picture with its Pan knob."
Then: "Most pads are mono and sit in the stereo picture with their Pan knob. A Bronze cymbal has a left and a right of its own, as wide as its Width knob on the Sound page says." *(True since 1.0.14: the cymbals of Pop Rock, GM Acoustic, Jazz, Metal and Orchestral.)*

## In "The Quick page and AGGRO", at Pitch, after "so a conga, a cowbell or a kick can be tuned to the song."

A drum that falls in pitch after the strike, as kicks and toms do, names the note that it falls to. *(The kicks of Pop Rock, GM Acoustic, Jazz and DnB, Breakbeat's Kick Room and Metal and Bells' Low Boom named the note of the drum's head in 1.0.14; the boom that one hears is a tone lower, and that is what they name now.)*

## In "The Sound page", at Attack

Instead of "Attack: fade-in time. Zero for drums, longer for swells and risers.": Attack: fade-in time. Zero for drums, longer for swells and risers, up to 4 seconds. A drum or a bell swells up to its strike, and a short note does not cut it off on the way.

At the hand drums, after "Attack is how far apart the fingers land": up to 50 ms; beyond that the stroke fades in.

At the bronze cymbals, after "Swell and Swell time are how far and how fast the highs swell in": past the cymbal's own time, the whole cymbal swells up to its strike.

## In the FX states, after "Dry: no reverb, echo, tape, compressor or glue, and every pad's Reverb and Delay at zero."

Turn a pad's Room or Echo up there, and only that pad has it.

## In "Undo and Redo", instead of "Fifty steps are kept while the window is open"

Fifty steps are kept as long as the project is open, also while the window is closed. They are not saved with the project.

## In "The pads", at "Copy and paste"

Copy pad and Paste pad work between two NiilBongos in the same project, too, and so do Copy layer and Paste layer.

## In "The kits", after "In the app, a program change from any MIDI input picks a kit."

A controller's panic button (MIDI's "all sound off") stops the groove on Play and everything that rings, in FL Studio and in the app.

## Automation, after "their own automation and MIDI learn"

A hit takes every setting as it stands when the hit starts. What rings already follows Level, Pan, Cutoff and Reverb while they move; Tune and Decay count for the next hit.

## Not to be written before Eetu has listened

The new brush and its grooves, the cinematic hits and their hall.
