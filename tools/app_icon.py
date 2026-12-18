# The standalone app's icon: an orange saw wave on the navy of the Classic look. Writes app/TapparSAW.ico.
# Drawn large and scaled down for each size, with fewer, thicker teeth for the small ones.
from PIL import Image, ImageDraw
import os

NAVY_TOP, NAVY_BOTTOM, ORANGE = (22, 54, 150), (6, 17, 56), (245, 126, 32)

def icon(size):
    big = 1024; img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    back = Image.new("RGBA", (big, big))
    for y in range(big):  # top to bottom gradient
        t = y / (big - 1); back.paste(tuple(round(a + (b - a) * t) for a, b in zip(NAVY_TOP, NAVY_BOTTOM)) + (255,), (0, y, big, y + 1))
    mask = Image.new("L", (big, big), 0); ImageDraw.Draw(mask).rounded_rectangle((24, 24, big - 24, big - 24), radius=220, fill=255)
    img.paste(back, (0, 0), mask)
    d = ImageDraw.Draw(img)
    teeth = 2  # long ramps and straight drops, so it reads as a saw wave even at 16 pixels
    left, right, low, high = 150, big - 150, 680, 340
    w = (right - left) / teeth; pts = []
    for k in range(teeth):  # a ramp up, then straight down
        x0 = left + k * w; pts += [(x0, low), (x0 + w, high), (x0 + w, low)] if k < teeth - 1 else [(x0, low), (x0 + w, high)]
    width = 110 if size <= 24 else 84 if size <= 48 else 70
    d.line(pts, fill=ORANGE + (255,), width=width, joint="curve")
    for x, y in (pts[0], pts[-1]):
        d.ellipse((x - width / 2, y - width / 2, x + width / 2, y + width / 2), fill=ORANGE + (255,))
    return img.resize((size, size), Image.LANCZOS)

here = os.path.dirname(os.path.abspath(__file__))
sizes = [16, 24, 32, 48, 64, 128, 256]
images = [icon(s) for s in sizes]
images[-1].save(os.path.join(here, "..", "app", "TapparSAW.ico"), sizes=[(s, s) for s in sizes], append_images=images[:-1])
images[-1].save("/tmp/icon256.png"); images[2].resize((128, 128), Image.NEAREST).save("/tmp/icon32x4.png"); images[0].resize((128, 128), Image.NEAREST).save("/tmp/icon16x8.png")
