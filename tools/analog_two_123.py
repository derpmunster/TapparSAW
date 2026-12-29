"""1.23: the five sounds that were nearly there, two ways each: python3 tools/analog_two_123.py   writes dev/run-123/analog-two.txt and -page.txt.
The owner's words: "let's highlight the sound characteristic a bit more" (Clang Report, Arena Tear, Flint Tongue, Glass Orbit), "a bit higher floor for the cutoff lfo" (Night Drive Sequence)."""
import re
MORE = ('A little more', 'Much more'); FLOOR = ('Higher floor', 'Higher still')
WAYS = {  # name: (from, phrase, what is played, what is different, the names of the ways, settings of the first, of the second)
    'Clang Report': ('sync', 'house offbeat', 'Cross mod: a metallic chord stab', 'More clang on the front of each chord, between pure sines so that it stays clean', MORE,
                     dict(CrossAmt=.27, CrossEnv=.26, O1Level=.2, O2Level=.85, Cutoff=3800, FDec=320), dict(CrossAmt=.33, CrossEnv=.42, O1Level=.1, O2Level=.9, Cutoff=5200, FDec=380, FSus=.16)),
    'Arena Tear': ('sync', 'trance anthem', 'Sync: a wide trance lead with teeth', 'The tear is louder, reaches higher and falls on every note', MORE,
                   dict(CrossAmt=.2, CrossEnv=.42, O1Level=.32, O2Level=.75, O2Voices=4, O2Detune=.14, FDec=420, FSus=.3, Cutoff=6500), dict(CrossAmt=.22, CrossEnv=.62, O1Level=.2, O2Level=.85, O2Voices=3, O2Detune=.1, FDec=380, FSus=.25, Cutoff=8000)),
    'Flint Tongue': ('sync', 'wave bass', 'Sync: a lean bass with a hard front', 'The synced pulse stands in front, and its sweep is longer', MORE,
                     dict(CrossAmt=.22, CrossEnv=.42, O1Level=.38, O2Level=.7, Cutoff=2000, FDec=220), dict(CrossAmt=.26, CrossEnv=.62, O1Level=.28, O2Level=.85, Cutoff=2900, FDec=260)),
    'Glass Orbit': ('sync', 'pad long', 'Sync: a glassy pad, its color drifting', 'More glass, and it drifts further over the four bars', MORE,
                    dict(CrossAmt=.32, L2Amt=.7, O1Level=.36, O2Level=.7, Cutoff=5000), dict(CrossAmt=.42, L2Amt=1, O1Level=.24, O2Level=.85, Cutoff=7500, ChMix=.22)),
    'Night Drive Sequence': ('big', 'wave roots', 'An 80s chase scene', 'The slow wave keeps its top, and its lowest point is higher: about 560 or 780 Hz in place of 400', FLOOR,
                             dict(Cutoff=1430, L2Amt=.34), dict(Cutoff=1700, L2Amt=.28)),
}
if __name__ == '__main__':
    rows, page = [], []; helpers = {}
    for name, (g, phrase, what, change, ways, *sets) in WAYS.items():
        for l in open(f'dev/run-123/analog-{g}.txt', encoding='utf-8'):
            n = l.split('|')[0]
            if n == 'Init@' + name: base = l.rstrip('\n').split('|', 1)[1]
            elif n in ('Init@Short Thump', 'Init@Soft Hat', 'Init@Soft Snare', 'Init@Thump', 'Init@Clap', 'Init@Hat', 'Init@Open Hat', 'Init@Snare', 'Init@Kick', 'Init@Short Rave'): helpers[n] = l
        for way, s in zip(ways, sets):
            t = base
            for k, v in s.items(): t, n = re.subn(rf'(^|\|){k}=[-\d.]+', rf'\g<1>{k}={v:g}', t); t += '' if n else f'|{k}={v:g}'
            rows.append(f'Init@{name} {way}|{t}\n')
        page.append(f'{name}|{phrase}|{what}|{change}|{ways[0]};{ways[1]}\n')
    open('dev/run-123/analog-two.txt', 'w', encoding='utf-8').writelines(rows + list(helpers.values())); open('dev/run-123/analog-two-page.txt', 'w', encoding='utf-8').writelines(page)
