"""The before and after of every guitar and bass preset, as one table to read (Markdown) and one to sort (TSV):
python3 dev/bench/guitars116_table.py <now.tsv> <now-heard.json> <out without ending>
Before is 1.15.0 (dev/run-116/before.tsv); what each preset is for stands in dev/run-116/uses.tsv; the ten checks are guitars116_check.py's."""
import json, sys
import guitars116_check as C
GUITAR = {7: 'nylon', 8: 'steel', 25: 'parlour', 26: 'twelve-string', 27: 'single coil', 28: 'humbucker', 29: 'jazz box', 30: 'ukulele', 31: 'mandolin', 32: 'banjo', 33: 'bass guitar'}
def f(r, k): return C.f(r, k)
def key(n): return n.replace(' ', '_').replace('/', '_')
def ring(r): return max(f(r, 'tail_lo'), f(r, 'tail_mid'))
def main(now, heard, out):
    N, B, H, HB = C.load(now), C.load('dev/run-116/before.tsv'), json.load(open(heard)), json.load(open('dev/run-116/before-heard.json'))
    cn, cb = C.checks(N, H), C.checks(B, HB); use = dict(l.rstrip('\n').split('\t') for l in open('dev/run-116/uses.tsv', encoding='utf-8') if l.strip())
    head = ['preset', 'category', 'guitar', 'what for', 'checks passed 1.15', 'checks passed 1.16', 'still open', 'rings on after letting go, s 1.15', '1.16', 'loudness, LUFS 1.15', '1.16', 'same note twice, brightness dB 1.15', '1.16', 'bars alike, % 1.15', '1.16', 'heard as itself 1.15', '1.16']
    rows = []
    for n, r in N.items():
        b = B.get(n); pat = r['pat'] == '1'; g = lambda q, k, s='%s': '' if q is None else s % q[k]
        rows.append([n, r['cat'], GUITAR.get(int(r['model']), r['model']), use.get(n, ''), '' if b is None else str(9 - len([k for k in cb[n] if k != 1])), str(9 - len([k for k in cn[n] if k != 1])), '; '.join(cn[n][k] for k in sorted(cn[n])),
                     '' if b is None else '%.2f' % ring(b), '%.2f' % ring(r), g(b, 'loud'), r['loud'], g(b, 'same_bri'), r['same_bri'], g(b, 'alike') if pat and b else '', r['alike'] if pat else '',
                     '' if b is None else '%.2f' % HB.get(key(n), {'own': 0})['own'], '%.2f' % H.get(key(n), {'own': 0})['own']])
    rows.sort(key=lambda x: (x[2] != 'bass guitar', x[2], x[1], x[0]))
    open(out + '.tsv', 'w', encoding='utf-8').write('\n'.join('\t'.join(x) for x in [head] + rows) + '\n')
    old = [x for x in rows if x[4]]; full = lambda c: sum(x[c] == '9' for x in rows if x[c])
    lines = ['# Guitars and basses, before (1.15.0) and after (1.16.0)', '', f'{len(rows)} presets, {len(old)} of them in 1.15.0. All nine measured checks passed: {full(4)} of {len(old)} before, {full(5)} of {len(rows)} now. The tenth, that every note lies on the strings, is a test of its own and holds for all.', '',
             'Checks: it stops when you let go, low end, noises, room, loudness against its neighbours, soft to hard, the same note twice, its own pattern, a listening program takes it for the instrument.', '']
    for g in dict.fromkeys(x[2] for x in rows):
        lines += ['', f'## {g[0].upper() + g[1:]}', '', '| Preset | What for | Passed 1.15 | Passed 1.16 | Rings on, s | Same note twice, dB | Still open |', '| --- | --- | --- | --- | --- | --- | --- |']
        for x in rows:
            if x[2] == g: lines.append(f"| {x[0]} | {x[3]} | {x[4] or 'new'} | {x[5]} | {(x[7] + ' → ') if x[7] else ''}{x[8]} | {(x[11] + ' → ') if x[11] else ''}{x[12]} | {x[6]} |")
    open(out + '.md', 'w', encoding='utf-8').write('\n'.join(lines) + '\n'); print(lines[2])
if __name__ == '__main__': main(*sys.argv[1:4])
