# unrun.py <part of a file's name> [least letters] [longest line] <export.json>...: the pieces of code that ran in none of the programs, see unrun.sh
import bisect, json, sys
js = [a for a in sys.argv[1:] if a.endswith('.json')]; rest = [a for a in sys.argv[1:] if not a.endswith('.json')]
want, least, longest = rest[0], int(rest[1]) if len(rest) > 1 else 1, int(rest[2]) if len(rest) > 2 else 170
files = {} # of each file its bytes, where its lines begin, and each byte's state: 0 no code, 1 code that never ran, 2 it ran
for path in js:
    for f in json.load(open(path))['data'][0]['files']:
        if want not in f['filename']: continue
        if f['filename'] not in files:
            raw = open(f['filename'], 'rb').read(); files[f['filename']] = raw, [0] + [i + 1 for i, c in enumerate(raw) if c == 10], bytearray(len(raw) + 1)
        raw, starts, state = files[f['filename']]; at = lambda line, column: min(starts[line - 1] + column - 1, len(raw))
        for a, b in zip(f['segments'], f['segments'][1:]): # line, column, count, has a count, begins a region, is a gap
            if a[3] and not a[5]:
                i, k = at(a[0], a[1]), at(b[0], b[1])
                state[i:k] = b'\2' * (k - i) if a[2] else bytes(max(1, x) for x in state[i:k])
for name, (raw, starts, state) in sorted(files.items()):
    pieces = []; i = state.find(1)
    while i >= 0:
        k = i
        while k < len(raw) and state[k] == 1: k += 1
        if pieces and not raw[pieces[-1][1]:i].strip(): pieces[-1][1] = k # nothing but blanks in between: one piece
        else: pieces.append([i, k])
        i = state.find(1, k)
    code = len(state) - state.count(0); print(f"{name.split('/src/')[-1]}: {100 * state.count(2) / max(1, code):.1f} % of its code ran, {len(pieces)} pieces did not")
    for a, b in pieces:
        text = ' '.join(raw[a:b].decode('utf8', 'replace').split()); line = bisect.bisect_right(starts, a)
        if len(text) >= least: print(f'  {line}:{a - starts[line - 1] + 1} ({len(text)}) {text[:longest]}')
