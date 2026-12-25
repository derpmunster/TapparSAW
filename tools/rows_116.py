"""1.16: read and change preset rows in engine/Presets.h by name, one setting at a time, everything else in the row left as it is.

    import rows_116 as R
    rows = R.Rows(); rows.get('Nylon Guitar')['RvMix']            # '0.13f'
    rows.put('Nylon Guitar', RvMix=.08, DlMix=None)               # None takes a setting out (back to the default patch)
    rows.trim('Nylon Guitar', 2.4); rows.note('Nylon Guitar', '…'); rows.save()
"""
import re
PATH = 'engine/Presets.h'
ROW = re.compile(r'^    \{(?P<cat>\d+), (?P<seq>\d), "(?P<name>[^"]+)", \{(?P<set>.*)\}, "(?P<pattern>[^"]*)", (?P<wave>\d+), (?P<morph>\d+), (?P<trim>-?[\d.]+)f?(?P<rest>[^\n]*)\},?$', re.M)

def text(v):
    if isinstance(v, str): return v
    if float(v) == int(v): return str(int(v))
    return ('%.4f' % v).rstrip('0') + 'f'

class Rows:
    def __init__(self, path=PATH):
        self.path = path; self.t = open(path, encoding='utf-8').read(); self.r = {}
        for m in ROW.finditer(self.t):
            d = m.groupdict(); d['set'] = [tuple(x.split(', ')) for x in re.findall(r'\{([^{}]+)\}', d['set'])]; d['raw'] = m.group(0); d['comma'] = m.group(0).endswith(','); self.r[d['name']] = d
        self.names = list(self.r)
    def get(self, name): return dict(self.r[name]['set'])
    def num(self, name, key, default=0.): v = self.get(name).get(key); return default if v is None else float(v.rstrip('f'))
    def model(self, name): return int(self.num(name, 'InsModel'))
    def put(self, name, **changes):
        s = self.r[name]['set']
        for k, v in changes.items():
            at = next((i for i, x in enumerate(s) if x[0] == k), None)
            if v is None:
                if at is not None: del s[at]
            elif at is None: s.append((k, text(v)))
            else: s[at] = (k, text(v))
    def trim(self, name, dB): self.r[name]['trim'] = '%.1f' % dB
    def pattern(self, name, steps): self.r[name]['pattern'] = steps; self.r[name]['seq'] = '1' if steps else '0'
    def line(self, name):
        d = self.r[name]
        return '    {%s, %s, "%s", {%s}, "%s", %s, %s, %s%s}%s' % (d['cat'], d['seq'], name, ', '.join('{%s}' % ', '.join(x) for x in d['set']), d['pattern'], d['wave'], d['morph'], d['trim'] + ('f' if '.' in d['trim'] else ''), d['rest'], ',' if d['comma'] else '')
    def save(self):
        n = 0
        for name, d in self.r.items():
            new = self.line(name)
            if new != d['raw']: assert self.t.count(d['raw']) == 1, name; self.t = self.t.replace(d['raw'], new); d['raw'] = new; n += 1
        open(self.path, 'w', encoding='utf-8').write(self.t); return n

if __name__ == '__main__': # every row reads and writes back as it is
    r = Rows(); bad = [n for n in r.names if r.line(n) != r.r[n]['raw']]; print(len(r.names), 'rows,', len(bad), 'would change by reading and writing them'); print(bad[:5])
