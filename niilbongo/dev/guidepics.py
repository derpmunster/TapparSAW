"""The pictures in the user's guide, taken from the plugin's own window. Build the DLL first (bash niilbongo/dev-test.sh), then
    python3 niilbongo/dev/guidepics.py /tmp/guidepics
writes 1-window, 2-stickers, 3-aggro, 4-sound, 5-touch, 6-flair, 7-looks, 8-cinematic, 9-synthetic and 10-fantasy as PNG files. They are uploaded to the online guide by
hand; dev/HANDOFF.md says where each one goes. Everything is taken at 200 %, so the pictures stay sharp in print."""
import shlex, subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]; OUT = Path(sys.argv[1]); OUT.mkdir(parents=True, exist_ok=True)
S = 2                                                        # 200 %: every number below is at 100 %
STICKER, WHITE, RULE = (0, 100, 54), (252, 253, 250), (128, 134, 130)  # the green of the stickers; a rule that shows on white and on dark pages

def shots(look, commands):
    subprocess.run(['bash', str(ROOT / 'niilbongo/dev/shots.sh'), f'{look},{100 * S}', *shlex.split(commands)], check=True)

def shot(name): return Image.open(f'/tmp/b/v_{name}.png').convert('RGB')
def cut(im, x0, y0, x1, y1): return im.crop((x0 * S, y0 * S, x1 * S, y1 * S))
def font(size, weight='Medium'): return ImageFont.truetype(str(ROOT / f'ui/fonts/IBMPlexSansCondensed-{weight}.ttf'), size * S)
def save(im, name): im.save(OUT / f'{name}.png'); print(name, *im.size)

HOUSE = 'click 36 620 pump 200 click 36 620 click 302 458 pump 1500'     # Play chooses House Main, a second click stops it; then the snare
QUICK, SOUND, TOUCH, FLAIR = (f'click {492 + 62 * i + 29} 32 pump 200' for i in (0, 1, 4, 5))
AWAY = 'move 700 560 pump 200'                                           # off every control, so the hint lines rest

shots(0, f'{HOUSE} move 682 328 shot gwin '                              # over Snap: the hint lines explain it
         f'drag 912 497 912 397 end {AWAY} shot gag100 drag 912 497 912 697 end {AWAY} shot gag0 dbl 912 497 {AWAY} shot gag50 '
         f'{TOUCH} {AWAY} shot gtouch {FLAIR} click 540 175 {AWAY} shot gflair')
shots(0, 'click 460 32 ' * 13 + f'pump 400 click 302 458 pump 1500 {SOUND} {AWAY} shot gsound')  # GM Acoustic, whose snare has two layers
shots(0, 'kit 0 rename 21 "My sound" shot gsta click 80 567 pump 200 shot gstb')         # banks A and B, with one pad renamed as a user might
shots(0, f'click 212 32 pump 600 click 212 32 pump 600 click 212 32 pump 600 click 80 567 pump 200 click 70 473 pump 1500 {QUICK} {AWAY} shot gcin')  # the last kit but two in the menu, its bank B
shots(0, f'click 212 32 pump 600 click 212 32 pump 600 click 165 567 pump 200 click 185 473 pump 1500 {QUICK} {AWAY} shot gsyn')  # the last kit but one, its bank D
shots(0, f'click 212 32 pump 600 click 122 567 pump 200 click 70 473 pump 1500 {QUICK} {AWAY} shot gfan')  # the last kit, its bank C

# 1. The whole window, its four areas numbered in the margins.
win = shot('gwin'); m = 42; page = Image.new('RGBA', (win.width + 2 * m * S, win.height), (0, 0, 0, 0)); page.paste(win, (m * S, 0)); d = ImageDraw.Draw(page)
for n, right, y0, y1 in ((1, False, 0, 63), (2, False, 68, 590), (3, True, 68, 590), (4, False, 595, 708)):
    side = (lambda v: page.width - v * S) if right else (lambda v: v * S); a, b = y0 * S + S, y1 * S - S; c, cy, r = side(15), (a + b) // 2, 14 * S
    d.line([(side(37), a), (side(32), a), (side(32), b), (side(37), b)], RULE, 2 * S)
    d.ellipse([c - r, cy - r, c + r, cy + r], STICKER); d.text((c, cy), str(n), WHITE, font(18, 'SemiBold'), 'mm')
save(page, '1-window')

# 2. One sticker of each shape, named.
a, b = shot('gsta'), shot('gstb'); ICE = a.getpixel((20 * S, 500 * S)); w, h = 104, 88
row = [(a, 0, 'Kick'), (a, 2, 'Snare, clap'), (a, 10, 'Hi-hat'), (a, 7, 'Tom'), (a, 13, 'Cymbal'), (b, 0, 'Percussion'), (b, 15, 'Riser, effect'), (b, 5, 'Your own')]
sheet = Image.new('RGB', ((8 * w + 16) * S, (h + 42) * S), ICE); d = ImageDraw.Draw(sheet)
for i, (im, pad, name) in enumerate(row):
    x, y = 18 + pad % 4 * 116, 429 - pad // 4 * 116; sheet.paste(cut(im, x, y, x + w, y + h), ((8 + i * w) * S, 8 * S))
    d.text(((8 + i * w + w / 2) * S, (h + 24) * S), name, WHITE, font(15), 'mm')
save(sheet, '2-stickers')

# 3. AGGRO mellow, as made and at its most aggressive.
three = [cut(shot(n), 820, 392, 1020, 575) for n in ('gag0', 'gag50', 'gag100')]; row = Image.new('RGB', (3 * three[0].width, three[0].height))
for i, im in enumerate(three): row.paste(im, (i * im.width, 0))
save(row, '3-aggro')

# 4 to 6. The pages, with the pad's display over them; Flair with its eight bars in the groove's pattern.
for name, src, end in (('4-sound', 'gsound', 520), ('5-touch', 'gtouch', 520), ('6-flair', 'gflair', 650)): save(cut(shot(src), 484, 66, 1040, end), name)

# 7. The header and the pads in the three looks.
looks = []
for look in (0, 1, 2): shots(look, f'{HOUSE} {AWAY} shot glook'); looks.append(cut(shot('glook'), 0, 0, 484, 592).resize((640, 783), Image.LANCZOS))
row = Image.new('RGBA', (3 * 640 + 2 * 48, 783), (0, 0, 0, 0))
for i, im in enumerate(looks): row.paste(im, (i * 688, 0))
save(row, '7-looks')

# 8. The cinematic kit on the Quick page, its bank with the timpani.
save(shot('gcin'), '8-cinematic')

# 9. The synthetic one, its bank with the risers.
save(shot('gsyn'), '9-synthetic')

# 10. The fantasy one, its bank with the horn, the organ and the storm.
save(shot('gfan'), '10-fantasy')
