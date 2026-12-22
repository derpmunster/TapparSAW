"""Writes ui/Wordmark.h: the letters of TapparSAW as outlines, leaning, with the saw teeth set to the letters above them.

    python3 tools/wordmark_113.py <SairaSemiCondensed-ExtraBold.ttf>

The letters start from Saira Semi Condensed ExtraBold (Omnibus-Type, SIL Open Font License); the spacing, the lean and the teeth are ours.
Units: the height of a capital is 1, the baseline is y 0, y grows downwards.
"""
import sys
from fontTools.ttLib import TTFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
LEAN, WORD, TEETH, DROP, TALL = .17, 'TapparSAW', {'S': 3, 'A': 4, 'W': 6}, .1, .2
SPACE = {('T', 'a'): -.075, ('r', 'S'): .05, ('S', 'A'): .0, ('A', 'W'): -.035}  # by eye, on top of the font's own
f = TTFont(sys.argv[1]); gs, cmap, cap = f.getGlyphSet(), f.getBestCmap(), f['OS/2'].sCapHeight
x, parts, teeth = 0., [[], []], []
for i, ch in enumerate(WORD):
    p = DecomposingRecordingPen(gs); gs[cmap[ord(ch)]].draw(p); out = parts[i > 5]; at = lambda q: ((q[0] / cap + x) + LEAN * q[1] / cap, -q[1] / cap); cur = None; xs = []
    for op, a in p.value:
        xs += [q[0] / cap for q in a if q]
        if op == 'moveTo': cur = a[0]; out.append(('M', at(cur)))
        elif op == 'lineTo': cur = a[0]; out.append(('L', at(cur)))
        elif op == 'qCurveTo':
            for k in range(len(a) - 1):
                q = a[k]; e = a[k + 1] if k == len(a) - 2 else ((a[k][0] + a[k + 1][0]) / 2, (a[k][1] + a[k + 1][1]) / 2)
                c1, c2 = [tuple(s + 2 / 3 * (m - s) for s, m in zip(z, q)) for z in (cur, e)]; out.append(('C', at(c1), at(c2), at(e))); cur = e
        elif op == 'curveTo': out.append(('C', *map(at, a))); cur = a[-1]
        elif op == 'closePath': out.append(('Z',))
    if i > 5:
        lo, hi, n = x + min(xs), x + max(xs), TEETH[ch]; lo -= LEAN * DROP; hi -= LEAN * DROP; w = (hi - lo) / n
        for k in range(n): teeth.append(((lo + w * k, DROP), (lo + w * (k + 1), DROP), (lo + w * (k + 1) - LEAN * TALL, DROP + TALL)))
    x += gs[cmap[ord(ch)]].width / cap + SPACE.get((ch, WORD[i + 1]) if i < 8 else None, 0) + .012
def code(name, ops):
    v = []
    for o in ops: v.append('{' + {'M': '0', 'L': '1', 'C': '2', 'Z': '3'}[o[0]] + ', {' + ', '.join([f'{c:.4f}f'.replace('-0.0000', '0.0000') for q in o[1:] for c in q]) + '}}')
    return f'static const Stroke {name}[] = {{\n' + '\n'.join('    ' + ','.join(v[i:i + 6]) + ',' for i in range(0, len(v), 6)) + '\n};\n'
ops = [o for t in teeth for o in (('M', t[0]), ('L', t[1]), ('L', t[2]), ('Z',))]
open('ui/Wordmark.h', 'w').write(f'''// The name as outlines (1.13, tools/wordmark_113.py): leaning letters, and saw teeth that begin and end with the letters over them.
// Not a font: Windows and the Mac draw the same shapes. The letters start from Saira Semi Condensed ExtraBold (SIL Open Font License).
#pragma once
namespace wordmark {{
struct Stroke {{ int op; float v[6]; }}; // 0 move, 1 line, 2 curve, 3 close. A capital is 1 high and stands on y 0; y grows downwards
static constexpr float kWidth = {x:.3f}f;
{code('kTappar', parts[0])}{code('kSaw', parts[1])}{code('kTeeth', ops)}
template <int N> static void add(Gdiplus::GraphicsPath& p, const Stroke (&s)[N], float x, float y, float cap) {{
    float a = 0, b = 0, sx = 0, sy = 0; auto X = [&](float v) {{ return x + cap * v; }}; auto Y = [&](float v) {{ return y + cap * v; }};
    for (const Stroke& o : s) {{
        const float* v = o.v;
        if (o.op == 0) {{ a = sx = X(v[0]); b = sy = Y(v[1]); }}
        else if (o.op == 1) {{ p.AddLine(a, b, X(v[0]), Y(v[1])); a = X(v[0]); b = Y(v[1]); }}
        else if (o.op == 2) {{ p.AddBezier(a, b, X(v[0]), Y(v[1]), X(v[2]), Y(v[3]), X(v[4]), Y(v[5])); a = X(v[4]); b = Y(v[5]); }}
        else {{ p.CloseFigure(); a = sx; b = sy; }}
    }}
}}
}}
''')
print('width', round(x, 3), 'teeth', len(teeth))
