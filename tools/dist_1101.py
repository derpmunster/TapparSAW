#!/usr/bin/env python3
"""1.10.1, the owner: "Let's experiment with different distortion types, and also use distortion more sparingly, with a lower mix %.
The proportion of distortion-heavy patches is quite high." Before: 264 of 717 presets used the Distortion effect (156 of 179 basses),
mostly Warm, Tube, Tape and Overdrive, and 120 were heavily distorted by measurement (dev/bench/dist.cpp: the distortion's share of
the sound at -10 dB or more), 85 of them basses, many with the filter drive at 80 % on top of the effect.
For every preset that distorts: the mix drops to at most 70 % of what it was, a common type (Warm, Tube, Tape, Overdrive) gives way to
one that fits the name or the role (spread through all 18), the drive and the filter drive are capped, and then the bench sets the
mix (and if needed the filter drive) so that the distortion stays under a target for its kind: names that are about grit keep the most
(names like "Distorted", "Fuzz", "Screech" and the hardstyle sounds keep their type and only lose 30 % of the mix; growls, snarls,
rasps, acid, lo-fi... stay under -10 dB), other basses and leads -13 dB, synths, plucks and effects -16 dB, pads and voices -18 dB.
A mix under 4 % turns the effect off, except where the name promises it ("Tape", "Tube", "Fuzz", "Lo-fi", "Vinyl", "crush"):
those give the filter drive's share to the effect and keep at least 10 % of it. Talk Box stays as the owner approved it in 1.8.1.
Run once from the repository root (--dry prints the plan), then python3 tools/finish_14.py --level <the names it prints>."""
import re, subprocess, sys, collections
sys.path.insert(0, 'tools')
from recipes import num
WARM, HARD, FOLD, TUBE, TAPE, DIODE, OVER, FUZZ, OCTAVE, ZIGZAG, BITCRUSH, LOFI, CONSOLE, TRANSFORMER, EXCITER, RECTIFY, BIAS, SQUASH = range(18)
NAMES = ["Warm", "Hard", "Fold", "Tube", "Tape", "Diode", "Overdrive", "Fuzz", "Octave", "Zigzag", "Bitcrush", "Lo-fi", "Console", "Transformer", "Exciter", "Rectify", "Bias", "Squash"]
STRONG = r"distort|fuzz|screech|scream|\bcrush|grind|gnarl|filth|chainsaw|raw style|hard kick|hard offbeat|hard runner|hard melody|squeezed"
GRIT = r"\b(grit|gritty|dirt|dirty|growl|snarl|rasp|buzz|buzzing|neuro|angry|teeth|jaw|static|voltage|bitcrush|lo-?fi|shortwave|gear|gearbox|cyborg|rust|acid|scrap|grime|anvil|iron|steel)\b"
BY_NAME = [  # the first that matches the name decides the type
    (r"fuzz", FUZZ), (r"\btape\b|cassette", TAPE), (r"lo-?fi|vinyl|dusty|shortwave|radio", LOFI), (r"\bbit\b|bitcrush|data|8-?bit|chip|scrap|pixel", BITCRUSH),
    (r"organ|drawbar|clav|rhodes|\bkeys\b|wurl|gospel|tube|valve", TUBE), (r"acid|303|squelch|diode", DIODE), (r"\bcrush", SQUASH),
    (r"hard kick|hard offbeat|hard arp|hard pluck|hardstyle|hard screech", HARD), (r"octave|offshore", OCTAVE), (r"808|\bsub\b|subs|iron|transformer", TRANSFORMER),
    (r"shine|sparkle|glass|crystal|silver|bright|\bair\b|excit", EXCITER), (r"voltage|circuit|electric|power grid|current|rectif", RECTIFY),
    (r"slap|punch|stomp|thump|bounce|club|squash|hydraulic", SQUASH), (r"velvet|honey|silk|bias", BIAS), (r"\bwarm", WARM), (r"console|desk|glue", CONSOLE),
    (r"horn|brass|foghorn", OVER), (r"growl|talk|yap|chatter|mouth|vowel|speak|wah", ZIGZAG), (r"neuro|snarl|rasp|cyborg|jaw|teeth|gear|rust|anvil|steel", RECTIFY),
    (r"magma|lurch|crawl|fold", FOLD)]
ROTATE = {  # by role, in turn, for the rest
    0: [TRANSFORMER, TUBE, BIAS, SQUASH, OVER, CONSOLE, TAPE, FOLD, WARM, DIODE], 1: [CONSOLE, TAPE, TUBE, EXCITER, SQUASH, TRANSFORMER, BIAS, WARM],
    2: [OVER, TUBE, BIAS, EXCITER, DIODE, TAPE, CONSOLE, WARM], 3: [TAPE, CONSOLE, EXCITER, TUBE, TRANSFORMER, WARM], 4: [SQUASH, EXCITER, CONSOLE, TAPE, BIAS, TUBE],
    5: [LOFI, BITCRUSH, TAPE, RECTIFY, FOLD, OCTAVE], 6: [TAPE, CONSOLE, TUBE]}
COMMON = (WARM, TUBE, TAPE, OVER)  # these were most of the library: they give way; rarer types were chosen on purpose and stay
NAMED = r"\btape\b|tube|fuzz|lo-?fi|vinyl|bitcrush|crush"
TARGET = {0: -13, 1: -16, 2: -13, 3: -18, 4: -16, 5: -16, 6: -18}
KEEP = ('Talk Box',)  # approved by the owner as it is

P = 'engine/Presets.h'; t = open(P, encoding='utf-8').read()
head, body = t.split('inline const Preset kPresets[]')
rows = list(re.finditer(r'^    \{(\d), (\d), "([^"]+)", \{(.*)\}, "([^"]*)", (\d+), (\d+), ([-\d.]+)f(?:, "\w*")?(?:, "[^"]*")?\},$', body, re.M))
turn = collections.Counter(); plan = []
for m in rows:
    cat, name, s = int(m[1]), m[3], m[4]
    if name == 'Init' or name in KEEP: continue
    v = {a: float(b) for a, b in re.findall(r'\{(\w+), ([-\d.]+)f?\}', s)}
    mix, typ, drive, fd, fdt = v.get('DistMix', 0), int(v.get('DistType', 0)), v.get('DistDrive', .4), v.get('FDrive', .15), int(v.get('FDriveType', 0))
    if not (mix > 0 or fd > .3 or (fd > .2 and fdt >= 2)): continue
    strong, grit = bool(re.search(STRONG, name, re.I)), bool(re.search(GRIT, name, re.I))
    target = 99 if strong else -10 if grit else TARGET[cat]
    new = typ
    if mix > 0 and typ in COMMON and not (strong and typ != WARM):
        new = next((ty for rx, ty in BY_NAME if re.search(rx, name, re.I)), None)
        if new is None: r = ROTATE[cat]; new = r[turn[cat] % len(r)]; turn[cat] += 1
    named = mix > 0 and bool(re.search(NAMED, name, re.I))  # the name promises the effect: it keeps some, and gets the filter drive's share
    if not (strong or grit):
        drive = min(drive, .45); fd = min(fd, .35); fdt = 1 if fdt == 3 else fdt
    else:
        drive = min(drive, .6); fd = min(fd, .6)
    if named and not strong: fd, fdt = min(fd, .15), 0
    plan.append(dict(name=name, cat=cat, target=target, type=new, oldtype=typ, drive=round(drive, 2), fd=round(fd, 2), fdt=fdt, oldmix=mix, maxmix=round(mix * .7, 2), named=named, kind='strong' if strong else 'grit' if grit else ''))
open('/tmp/dist_fit_in.txt', 'w').write(''.join('%s|DistType=%d|DistDrive=%g|FDrive=%g|FDriveType=%d|target=%g|maxmix=%g\n' % (p['name'], p['type'], p['drive'], p['fd'], p['fdt'], p['target'], p['maxmix']) for p in plan))
print(len(plan), 'presets to fit;', collections.Counter(p['kind'] or 'other' for p in plan))
print('types after:', collections.Counter(NAMES[p['type']] for p in plan if p['maxmix'] > 0).most_common())
if '--dry' in sys.argv: sys.exit()
ORIGINAL = {m[3]: m[0] for m in rows}
def build(src, out): subprocess.run('g++ -std=c++17 -O3 -march=native -w -I. %s engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o %s' % (src, out), shell=True, check=True)
def judge(names):  # trouble and loudness of these presets as Presets.h has them now
    build('tools/finish_14.cpp', '/tmp/finish_14_judge'); out = {}
    for k in range(0, len(names), 8):
        ps = [subprocess.Popen(['/tmp/finish_14_judge', '--level', n], stdout=subprocess.PIPE, text=True) for n in names[k:k + 8]]
        for p in ps:
            for l in p.communicate()[0].splitlines(): f = l.split('|'); out[f[0]] = (float(f[1]), float(f[2]))
    return out
def fit(items):
    open('/tmp/dist_fit_in.txt', 'w').write(''.join('%s|DistType=%d|DistDrive=%g|FDrive=%g|FDriveType=%d|target=%g|maxmix=%g\n' % (p['name'], p['type'], p['drive'], p['fd'], p['fdt'], p['target'], p['maxmix']) for p in items))
    build('dev/bench/dist.cpp', '/tmp/dist'); out = {}
    ps = [subprocess.Popen(['/tmp/dist', 'fit', '/tmp/dist_fit_in.txt', str(k), '4'], stdout=subprocess.PIPE, text=True) for k in range(4)]
    for p in ps:
        for l in p.communicate()[0].splitlines(): f = l.split('|'); out[f[0]] = dict(x.split('=') for x in f[1:])
    return out
def put(row, k, val):
    val = num(val); mm = re.search(r'\{%s, [-\d.]+f?\}' % k, row)
    return row[:mm.start()] + '{%s, %s}' % (k, val) + row[mm.end():] if mm else row.replace('}}, "', '}, {%s, %s}}, "' % (k, val), 1)
def drop(row, k): return re.sub(r', \{%s, [-\d.]+f?\}|\{%s, [-\d.]+f?\}, ' % (k, k), '', row, count=1)
def rewrite(p, r):  # the original row with the fitted settings
    row = ORIGINAL[p['name']]; new = row; mix = float(r['DistMix'])
    if p['named'] and mix < .1: mix = min(.1, p['maxmix'])
    if mix > 0: new = put(put(put(new, 'DistMix', mix), 'DistType', int(float(r['DistType']))), 'DistDrive', float(r['DistDrive']))
    elif p['oldmix'] > 0: new = drop(drop(drop(drop(new, 'DistMix'), 'DistType'), 'DistDrive'), 'DistTone')
    fdn, old = float(r['FDrive']), (float(re.search(r'\{FDrive, ([\d.]+)f?\}', row)[1]) if '{FDrive,' in row else .15)
    if abs(fdn - old) > .001: new = put(new, 'FDrive', fdn) if abs(fdn - .15) > .001 else drop(new, 'FDrive')
    ftn, oft = int(r['FDriveType']), (int(re.search(r'\{FDriveType, (\d+)\}', row)[1]) if '{FDriveType,' in row else 0)
    if ftn != oft: new = put(new, 'FDriveType', ftn) if ftn else drop(new, 'FDriveType')
    p.update(mix=mix, fdn=fdn, fdt=ftn, dirt=float(r['dirt']))
    return new
def save(newrows):
    global body
    t2 = open(P, encoding='utf-8').read(); h2, b2 = t2.split('inline const Preset kPresets[]')
    for name, new in newrows.items():
        cur = next(m[0] for m in re.finditer(r'^    \{\d, \d, "%s", .*$' % re.escape(name), b2, re.M)); b2 = b2.replace(cur, new)
    open(P, 'w', encoding='utf-8').write(h2 + 'inline const Preset kPresets[]' + b2)
def level(names, how='--level'): subprocess.run(['python3', 'tools/finish_14.py', how] + names, check=True, stdout=subprocess.DEVNULL)
names = [p['name'] for p in plan]; before = judge(names); vol0 = {n: float(re.search(r', (-?[\d.]+)f(?:, "[^"]*")*\},$', ORIGINAL[n])[1]) for n in names}
out = fit(plan); save({p['name']: rewrite(p, out[p['name']]) for p in plan}); level(names); after = judge(names)
def trim(n): return float(re.search(r'"%s", .*, (-?[\d.]+)f(?:, "[^"]*")*\},$' % re.escape(n), open(P, encoding='utf-8').read(), re.M)[1])
def quiet(n): return after[n][1] < before[n][1] - 1.5 or (trim(n) >= 11.95 and after[n][1] < before[n][1] - 1)
def polish(ns):
    ns = [n for n in ns if not quiet(n) and after[n][0] > before[n][0] + 2]
    if ns: level(ns, '--polish'); after.update(judge(ns))
    return ns
bright = polish(names)
milder = [p for p in plan if quiet(p['name']) or after[p['name']][0] > before[p['name']][0] + 3]
for p in milder: p.update(target=p['target'] + 3, maxmix=max(p['maxmix'], round(p['oldmix'] * .85, 2)), type=p['oldtype'], milder=True)
if milder:
    mn = [p['name'] for p in milder]; out2 = fit(milder); save({p['name']: rewrite(p, out2[p['name']]) for p in milder}); level(mn); after.update(judge(mn))
    bright = [n for n in bright if n not in mn] + polish(mn)
back = [p for p in milder if quiet(p['name']) or after[p['name']][0] > before[p['name']][0] + 3]
if back: save({p['name']: ORIGINAL[p['name']] for p in back})
for p in back: p.update(mix=p['oldmix'], type=p['oldtype'], reverted=True)
quiet_ = milder
final = judge(names)
open('/tmp/dist_plan.txt', 'w').write(''.join('%s|%s|%s->%s|mix %.2f->%.2f|fd %.2f %s|dirt %.1f|%s|trouble %.1f->%.1f|loud %.1f->%.1f%s\n' % (p['name'], p['cat'], NAMES[p['oldtype']], NAMES[p['type']], p['oldmix'], p['mix'], p.get('fdn', 0), ['Soft', 'Warm', 'Bite', 'Fuzz'][p['fdt']], p.get('dirt', 0), p['kind'], before[p['name']][0], final[p['name']][0], before[p['name']][1], final[p['name']][1], (' REVERTED' if p.get('reverted') else ' milder' if p.get('milder') else '') + (' polished' if p['name'] in bright and not p.get('reverted') else '')) for p in plan))
changed = [p for p in plan if not p.get('reverted')]
print(len(changed), 'changed,', sum(p['oldmix'] > 0 and p['mix'] == 0 for p in changed), 'without the effect now;', len(milder), 'got a milder cut,', len(back), 'kept their old settings;', len(bright), 'polished')
print('trouble worse by more than 2:', sum(final[n][0] > before[n][0] + 2 for n in names), ' better by more than 2:', sum(final[n][0] < before[n][0] - 2 for n in names))
