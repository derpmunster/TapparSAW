"""1.17: the sounds that the owner picked on the listening page go into engine/Presets.h. dev/run-117/taken.txt holds them, one a line:

    Name|Setting=value|Pattern=0! . 0|Trim=1.5                     a preset that is there already: only what stands here changes
    Name|Sub=Acid                                                 a preset that moves to a subcategory of the menu
    -Name                                                         a preset that goes. A project saved with it keeps its sound, because projects hold every setting themselves
    +Name|Kind=0|Sub=Acid|Order=RDPCEX|Setting=value|Trim=1.5      a new preset, at the end of its category (Kind); Trim is its level in dB

Morph=52 names the recording by its place in engine/Imprints.cpp, from 1 on, and Wave=27 a drawn wave as presetWave() counts them.

Run from the repository root; safe to run again. Another list can be named: dev/run-116/reel-sounds.txt has the sounds that the owner tuned for 1.16.0's reel. Then: tools/tags_15.py (styles), tools/character_111.py (what each preset measures like)."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows_116 as R

LIST = sys.argv[1] if len(sys.argv) > 1 else 'dev/run-117/taken.txt'
def dB(v): s = ('%.2f' % float(v)).rstrip('0'); return s + '0' if s.endswith('.') else s
def value(v): x = float(v); return str(int(x)) if x == int(x) else ('%.4f' % x).rstrip('0') + 'f'

def main():
    known = set(re.findall(r'\w+', re.sub(r'//.*', '', open('engine/Params.h', encoding='utf-8').read().split('enum Param {')[1].split('NumParams')[0])))
    rows = R.Rows(); changed = added = gone = 0
    for l in open(LIST, encoding='utf-8'):
        l = l.rstrip('\n')
        if not l or l[0] == '#': continue
        if l[0] == '-':
            r = rows.r.pop(l[1:], None)
            if r and r['raw']: assert rows.t.count(r['raw']) == 1, l; rows.t = rows.t.replace('\n' + r['raw'], ''); gone += 1
            continue
        name, *parts = l.split('|'); d = dict(p.split('=', 1) for p in parts); more = {k: d.pop(k, None) for k in ('Kind', 'Sub', 'Order', 'Pattern', 'Trim', 'Morph', 'Wave')}
        unknown = set(d) - known
        if unknown: sys.exit(f'{name}: no such setting: {sorted(unknown)}')
        fresh = name[0] == '+'; name = name.lstrip('+')
        if name not in rows.r:
            if not fresh: sys.exit(f'{name}: no such preset')
            rows.r[name] = dict(cat=more['Kind'], seq='0', name=name, set=[], pattern='', wave='0', morph='0', trim='0.0', rest='', raw=None, comma=True); added += 1
        else: changed += 1
        r = rows.r[name]
        for k, v in d.items():
            at = next((i for i, x in enumerate(r['set']) if x[0] == k), None)
            if at is None: r['set'].append((k, value(v)))
            else: r['set'][at] = (k, value(v))
        if more['Pattern'] is not None: rows.pattern(name, more['Pattern'])
        if (d.get('SeqOn'), d.get('SeqMode')) == ('1', '1'): r['seq'] = '1'  # an arpeggio plays by itself too, without a pattern (1.23)
        if more['Trim'] is not None: r['trim'] = dB(more['Trim'])
        if more['Wave'] is not None: r['wave'] = str(int(more['Wave']))
        if more['Morph'] is not None: r['morph'] = str(int(more['Morph']))
        if more['Sub'] and not fresh: o = re.match(r', "(\w+)"', r['rest']); r['rest'] = (', "%s"' % o[1] if o else ', nullptr') + ', "%s"' % more['Sub']  # a preset that moves to a subcategory
        if fresh: r['rest'] = (', "%s"' % more['Order'] if more['Order'] else ', nullptr' if more['Sub'] else '') + (', "%s"' % more['Sub'] if more['Sub'] else '')
    t = rows.t
    for name, r in rows.r.items():  # the new ones after the last preset of their category
        if r['raw'] is None:
            last = [x for x in rows.r.values() if x['cat'] == r['cat'] and x['raw']][-1]; at = t.index(last['raw']) + len(last['raw']); line = rows.line(name)
            t = t[:at] + '\n' + line + t[at:]; r['raw'] = line
        elif rows.line(name) != r['raw']: assert t.count(r['raw']) == 1, name; t = t.replace(r['raw'], rows.line(name)); r['raw'] = rows.line(name)
    open(rows.path, 'w', encoding='utf-8').write(t); print(changed, 'presets changed,', added, 'new,', gone, 'gone,', len(rows.r), 'with Init')

if __name__ == '__main__': main()
