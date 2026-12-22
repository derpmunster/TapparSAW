"""Draws NiilBongo's icon and the pictures in its installers from the letters of the window's own name:

    python3 niilbongo/installer/pictures.py

    ../app/NiilBongo.ico  the app's and the installer's icon, drawn anew for each size
    wizard-<height>.png   Windows, the last page's left side: the name on its sticker, on the header's green. One for each screen scaling
    corner-<size>.png     Windows, the other pages' top right corner: the icon with room around it
    mac-background.png    the Mac's installer window, bottom left, at 2x: the sticker alone, clear around it, for light and dark windows
"""
import re, struct, sys
from io import BytesIO
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
ICON = OUT / 'NiilBongo.ico' if len(sys.argv) > 1 else HERE / '../app/NiilBongo.ico'
GREEN, YELLOW, BLACK, WHITE = (0, 104, 56, 255), (255, 208, 0, 255), (22, 24, 23, 255), (250, 250, 246, 255)  # Classic's header and the stickers' inks (ui/DrumPanel.cpp)
FINE = 8  # everything is drawn this much larger, then shrunk

# The outlines in ui/Wordmark.h: a capital is 1 high and stands on y 0. A letter's hole is a ring inside its ring.
rings, now = [], None
for op, args in re.findall(r'\{(\d), \{([^}]*)\}\}', (HERE / '../ui/Wordmark.h').read_text(encoding='utf-8')):
    v = [float(a.strip().rstrip('f')) for a in args.split(',') if a.strip()]
    if op == '0': rings.append([tuple(v)])
    elif op == '1': rings[-1].append(tuple(v))
    elif op == '2':
        a, b, c, d = now, v[:2], v[2:4], v[4:]
        rings[-1] += [tuple((1 - t) ** 3 * p + 3 * (1 - t) ** 2 * t * q + 3 * (1 - t) * t * t * r + t ** 3 * s for p, q, r, s in zip(a, b, c, d)) for t in (i / 16 for i in range(1, 17))]
    if op != '3': now = rings[-1][-1]
left = lambda r: min(x for x, y in r)
right = lambda r: max(x for x, y in r)
NAME = rings
N, B = [r for r in rings if left(r) < .01], [r for r in rings if 2.5 < left(r) < 3.3]
NB = N + [[(x - left(B[0]) + right(N[0]) + .19, y) for x, y in r] for r in B]


def sticker(im, box, letters, cap, edge, corner):
    """A yellow sticker with a white die-cut edge, the letters `cap` high in its middle. box is left, top, right, bottom."""
    d = ImageDraw.Draw(im); x0, y0, x1, y1 = box
    d.rounded_rectangle((x0, y0, x1 - 1, y1 - 1), corner + edge, WHITE); d.rounded_rectangle((x0 + edge, y0 + edge, x1 - edge - 1, y1 - edge - 1), corner, YELLOW)
    x = (x0 + x1 - cap * max(map(right, letters))) / 2; y = (y0 + y1 + cap) / 2; ink = Image.new('1', im.size)
    for r in letters:
        one = Image.new('1', im.size); ImageDraw.Draw(one).polygon([(x + a * cap, y + b * cap) for a, b in r], 1); ink = ImageChops.logical_xor(ink, one)
    im.paste(BLACK, (0, 0), ink)


def name(w):
    """The name's sticker, w pixels wide, in the proportions of nameSticker() in ui/DrumPanel.cpp."""
    full = right(max(NAME, key=right)) * 20 + 30; k = w * FINE / full; h = round(42 * w / full)
    im = Image.new('RGBA', (w * FINE, h * FINE), WHITE[:3] + (0,)); sticker(im, (0, 0, w * FINE, h * FINE), NAME, 20 * k, 3 * k, 5 * k)
    return im.resize((w, h), Image.BOX)


def icon(n):
    """NB on a sticker on green. The smallest ones fill their square and have larger letters, to stay readable."""
    s = n * FINE; u = s / 64; small = n <= 24; im = Image.new('RGBA', (s, s), GREEN[:3] + (0,)); m = 0 if small else 2 * u
    ImageDraw.Draw(im).rounded_rectangle((m, m, s - m - 1, s - m - 1), (10 if small else 12) * u, GREEN)
    sticker(im, (3 * u, 12 * u, 61 * u, 52 * u) if small else (7 * u, 15 * u, 57 * u, 49 * u), NB, (25 if small else 20) * u, (4 if small else 3) * u, 3.5 * u)
    return im.resize((n, n), Image.BOX)


def ico(images):
    """Large ones as PNG, the others as plain bitmaps, which every Windows program can read."""
    parts = []
    for im in images:
        n = im.width; b = BytesIO()
        if n > 64: im.save(b, 'PNG')
        else:
            r, g, bl, a = im.split(); row = (n + 31) // 32 * 4
            b.write(struct.pack('<IiiHHIIiiII', 40, n, 2 * n, 1, 32, 0, 0, 0, 0, 0, 0) + Image.merge('RGBA', (bl, g, r, a)).transpose(Image.FLIP_TOP_BOTTOM).tobytes() + bytes(row * n))
        parts.append((n, b.getvalue()))
    at = 6 + 16 * len(parts); head = struct.pack('<HHH', 0, 1, len(parts))
    for n, p in parts: head += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(p), at); at += len(p)
    return head + b''.join(p for n, p in parts)


OUT.mkdir(parents=True, exist_ok=True)
ICON.write_bytes(ico([icon(n) for n in (256, 64, 48, 32, 24, 16)]))
for w, h in ((202, 386), (269, 515), (336, 643), (403, 772), (430, 824), (498, 953), (534, 1022)):  # Inno Setup's sizes at 100 to 250 %
    im = Image.new('RGB', (w, h), GREEN[:3]); at = round(w * 16 / 202); s = name(w - 2 * at); im.paste(s, (at, at), s); im.save(OUT / f'wizard-{h}.png')
for n in (58, 77, 97, 116, 124, 143, 159):
    m = round(n * .14); im = Image.new('RGBA', (n, n), GREEN[:3] + (0,)); im.paste(icon(n - 2 * m), (m, m)); im.save(OUT / f'corner-{n}.png')
s = name(300); im = Image.new('RGBA', (s.width + 40, s.height + 40), WHITE[:3] + (0,)); im.paste(s, (40, 0)); im.save(OUT / 'mac-background.png', dpi=(144, 144))
