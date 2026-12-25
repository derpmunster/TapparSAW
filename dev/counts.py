#!/usr/bin/env python3
"""Sets the number of presets, and of new acid sounds, in every text that names them:
README.md twice, the release notes, the handoff, and the guide's new parts (there in angle brackets).

    python3 dev/counts.py            # after new sounds have gone into engine/Presets.h
    python3 dev/counts.py --check    # only says what would change

CLAUDE.md names the counts of published versions, so it is left alone. It stops if a text no longer has the
sentence it looks for: then change the pattern here with the sentence there.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import rows_116  # noqa: E402

ACID_BEFORE = 7  # acid sounds that 1.16.0 had already


def put(path, pattern, new, places=1):
    file = os.path.join(ROOT, path)
    text = open(file, encoding='utf-8').read()
    found = len(re.findall(pattern, text))
    if found != places:
        sys.exit(f'{path}: found {found} places instead of {places} for {pattern}')
    after = re.sub(pattern, new, text)
    print(f'{path}: {"changed" if after != text else "right already"}')
    if after != text and '--check' not in sys.argv:
        open(file, 'w', encoding='utf-8').write(after)


os.chdir(ROOT)
rows = rows_116.Rows()
presets = f"{sum(name != 'Init' for name in rows.names):,}"
acid = str(sum('Acid' in str(rows.r[name]['rest']) for name in rows.names) - ACID_BEFORE)
print(f'{presets} presets, {acid} new acid sounds')

put('README.md', r'\b1,\d\d\d(?= presets)', presets, 2)
put('dev/release-notes.md', r'\b1,\d\d\d(?= presets\.)', presets)
put('dev/HANDOFF.md', r'\b1,\d\d\d(?= presets\)\. )', presets)
put('dev/run-117/guide-117.md', r'<1,\d\d\d>', f'<{presets}>', 2)
for path in ('dev/release-notes.md', 'dev/run-117/changes-117.md'):
    put(path, r'\b\d\d(?= new sounds, from bass lines)', acid)
put('dev/run-117/guide-117.md', r'<\d\d>(?= sounds, lines with)', f'<{acid}>')
put('dev/HANDOFF.md', r'\b\d\d(?= new acid sounds)', acid)
