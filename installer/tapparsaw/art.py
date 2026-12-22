# TapparSAW's pictures for the installers, from the wordmark in ui/Wordmark.h and the app's icon. Writes the PNG files beside this script.
#   wizard-*.png          Windows, the left side of the last page (Inno Setup picks the size for the screen's scale)
#   corner-*.png          Windows, the icon at the top right, with a margin of its own
#   mac-background.png    Mac, the lower left corner of the Installer window, drawn for twice the pixels
import os, re
from PIL import Image, ImageChops, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, "..", "..")
WHITE, ORANGE = (255, 255, 255), (247, 130, 32)  # the window's Classic look, ui/Skins.h
OVER = 6  # drawn this much larger, then scaled down

def shapes(name):  # one of the wordmark's parts as closed outlines, a capital 1 high standing on y 0
    text = open(os.path.join(ROOT, "ui", "Wordmark.h")).read(); body = re.search(r"Stroke " + name + r"\[\] = \{(.*?)\n\};", text, re.S).group(1)
    out, at = [], (0, 0)
    for op, v in re.findall(r"\{(\d), \{([^}]*)\}\}", body):
        v = [float(x.rstrip("f")) for x in v.replace(" ", "").split(",") if x]
        if op == "0": out.append([(v[0], v[1])]); at = (v[0], v[1])
        elif op == "1": out[-1].append((v[0], v[1])); at = (v[0], v[1])
        elif op == "2":
            for k in range(1, 13):
                t = k / 12; u = 1 - t; w = (u * u * u, 3 * u * u * t, 3 * u * t * t, t * t * t); p = (at, v[0:2], v[2:4], v[4:6])
                out[-1].append((sum(a * q[0] for a, q in zip(w, p)), sum(a * q[1] for a, q in zip(w, p))))
            at = (v[4], v[5])
    return out

def wordmark(cap):  # the name on clear ground, as wide as 7.42 capitals and 1.36 high with its teeth
    size = (round(7.45 * cap * OVER), round(1.36 * cap * OVER)); img = Image.new("RGBA", size, (0, 0, 0, 0))
    for names, colour in ((("kTappar",), WHITE), (("kSaw", "kTeeth"), ORANGE)):
        mask = Image.new("1", size)
        for outline in sum((shapes(n) for n in names), []):
            one = Image.new("1", size); ImageDraw.Draw(one).polygon([(x * cap * OVER, (y + 1.03) * cap * OVER) for x, y in outline], fill=1)
            mask = ImageChops.logical_xor(mask, one)  # an outline inside another is a hole
        img.paste(colour + (255,), (0, 0), mask.convert("L"))
    return img

icon = Image.open(os.path.join(ROOT, "app", "TapparSAW.ico")); icon.size = (256, 256); icon = icon.convert("RGBA")

for w, h in ((202, 386), (269, 515), (336, 643), (403, 772), (430, 824), (498, 953), (534, 1022)):
    strip = Image.new("RGBA", (w, h), (0, 0, 0, 0)); word = wordmark(h * .118).rotate(90, expand=True); word = word.resize((round(word.width / OVER), round(word.height / OVER)), Image.LANCZOS)
    strip.alpha_composite(word, ((w - word.width) // 2, (h - word.height) // 2)); strip.save(os.path.join(HERE, f"wizard-{w}.png"))
for s in (58, 77, 97, 116, 124, 143, 159):
    pic = Image.new("RGBA", (s, s), (0, 0, 0, 0)); i = round(s * .72); pic.alpha_composite(icon.resize((i, i), Image.LANCZOS), ((s - i) // 2,) * 2); pic.save(os.path.join(HERE, f"corner-{s}.png"))
pic = Image.new("RGBA", (300, 300), (0, 0, 0, 0)); pic.alpha_composite(icon.resize((208, 208), Image.LANCZOS), (40, 52)); pic.save(os.path.join(HERE, "mac-background.png"), dpi=(144, 144))
