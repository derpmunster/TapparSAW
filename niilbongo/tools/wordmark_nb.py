"""Writes niilbongo/ui/Wordmark.h: NIILBONGO as outlines, for the sticker at the top left of the window (1.0.13).

    python3 niilbongo/tools/wordmark_nb.py <SairaSemiCondensed-ExtraBold.ttf>

The letters start from Saira Semi Condensed ExtraBold (Omnibus-Type, SIL Open Font License), the face TapparSAW's name is drawn from,
so the two plugins sign their windows alike; the spacing is ours. Upright, where TapparSAW leans: a sticker is blunt, a saw is fast.
Units: the height of a capital is 1, the baseline is y 0, y grows downwards.
"""
import sys
from fontTools.ttLib import TTFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
WORD, TRACK = 'NIILBONGO', .035
SPACE = {('I', 'I'): -.01, ('I', 'L'): -.01, ('L', 'B'): .02, ('O', 'N'): .0, ('N', 'G'): .0}  # by eye, on top of the font's own
f = TTFont(sys.argv[1]); gs, cmap, cap = f.getGlyphSet(), f.getBestCmap(), f['OS/2'].sCapHeight
x, ops, lo, hi = 0., [], 1e9, -1e9
for i, ch in enumerate(WORD):
    p = DecomposingRecordingPen(gs); gs[cmap[ord(ch)]].draw(p); at = lambda q: (q[0] / cap + x, -q[1] / cap); cur = None
    for op, a in p.value:
        for q in a:
            if q: lo, hi = min(lo, q[0] / cap + x), max(hi, q[0] / cap + x)
        if op == 'moveTo': cur = a[0]; ops.append(('M', at(cur)))
        elif op == 'lineTo': cur = a[0]; ops.append(('L', at(cur)))
        elif op == 'qCurveTo':
            for k in range(len(a) - 1):
                q = a[k]; e = a[k + 1] if k == len(a) - 2 else ((a[k][0] + a[k + 1][0]) / 2, (a[k][1] + a[k + 1][1]) / 2)
                c1, c2 = [tuple(s + 2 / 3 * (m - s) for s, m in zip(z, q)) for z in (cur, e)]; ops.append(('C', at(c1), at(c2), at(e))); cur = e
        elif op == 'curveTo': ops.append(('C', *map(at, a))); cur = a[-1]
        elif op == 'closePath': ops.append(('Z',))
    x += gs[cmap[ord(ch)]].width / cap + TRACK + (SPACE.get((ch, WORD[i + 1]), 0) if i + 1 < len(WORD) else 0)
# start the first letter at x 0
ops = [(o[0], *[(q[0] - lo, q[1]) for q in o[1:]]) for o in ops]
v = ['{' + {'M': '0', 'L': '1', 'C': '2', 'Z': '3'}[o[0]] + ', {' + ', '.join([f'{c:.4f}f'.replace('-0.0000', '0.0000') for q in o[1:] for c in q]) + '}}' for o in ops]
body = '\n'.join('    ' + ','.join(v[i:i + 6]) + ',' for i in range(0, len(v), 6))
open('niilbongo/ui/Wordmark.h', 'w').write(f'''// NIILBONGO as outlines (1.0.13, niilbongo/tools/wordmark_nb.py), for the sticker at the top left of the window.
// Not a font: Windows and the Mac draw the same shapes. The letters start from Saira Semi Condensed ExtraBold (SIL Open Font License).
#pragma once
namespace nbmark {{
struct Stroke {{ int op; float v[6]; }}; // 0 move, 1 line, 2 curve, 3 close. A capital is 1 high and stands on y 0; y grows downwards
static constexpr float kWidth = {hi - lo:.3f}f;
static const Stroke kName[] = {{
{body}
}};

// Adds the outlines to a path: the capitals `cap` high, standing on y, starting at x. Fill the path to draw them.
static void add(Gdiplus::GraphicsPath& p, float x, float y, float cap) {{
    float a = 0, b = 0, sx = 0, sy = 0; auto X = [&](float v) {{ return x + cap * v; }}; auto Y = [&](float v) {{ return y + cap * v; }};
    for (const Stroke& o : kName) {{
        const float* v = o.v;
        if (o.op == 0) {{ a = sx = X(v[0]); b = sy = Y(v[1]); }}
        else if (o.op == 1) {{ p.AddLine(a, b, X(v[0]), Y(v[1])); a = X(v[0]); b = Y(v[1]); }}
        else if (o.op == 2) {{ p.AddBezier(a, b, X(v[0]), Y(v[1]), X(v[2]), Y(v[3]), X(v[4]), Y(v[5])); a = X(v[4]); b = Y(v[5]); }}
        else {{ p.CloseFigure(); a = sx; b = sy; }}
    }}
}}
}} // namespace nbmark
''')
print('width', round(hi - lo, 3), 'ops', len(ops))
