"""Generates the 48x48 HOME-menu icon, the 256x128 flat banner, the 3D-banner source image and a
short banner jingle, all from the site's own 16x16 favicon (assets/source/rule34-favicon.ico,
downloaded from https://rule34.xxx/favicon.ico).

  python assets/make_art.py
"""
import math, struct, sys, wave
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).parent
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
FAVICON = HERE / "source" / "rule34-favicon.ico"

# Colours taken from the favicon itself
GREEN, DARK, LIGHT = (0x33, 0x66, 0x33), (0x00, 0x33, 0x00), (0x99, 0xff, 0x99)
BG_TOP, BG_BOT = (0x3f, 0x7a, 0x3f), (0x1a, 0x40, 0x1a)


def favicon(scale):
    """The favicon blown up with nearest-neighbour, so every original pixel stays a crisp square."""
    im = Image.open(FAVICON).convert("RGBA")
    # its two corner pixels are almost-transparent white (alpha 1): make them fully transparent
    im.putdata([(0, 0, 0, 0) if p[3] < 16 else p for p in im.getdata()])
    return im.resize((im.width * scale, im.height * scale), Image.NEAREST)


def font(size):
    for name in ("seguibl.ttf", "arialbd.ttf", "segoeuib.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def gradient(w, h, top, bot):
    img = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        d.line([(0, y), (w, y)], fill=tuple(int(a + (b - a) * t) for a, b in zip(top, bot)) + (255,))
    return img


def shadow(img, blur, alpha=150):
    sh = Image.new("RGBA", img.size, (0, 0, 0, 0))
    sh.putalpha(img.getchannel("A").point(lambda a: a * alpha // 255))
    return sh.filter(ImageFilter.GaussianBlur(blur))


def make_icon():
    # 16x16 favicon x3 = exactly 48x48: the HOME Menu icon is the favicon, pixel for pixel.
    favicon(3).save(OUT / "icon.png")


def make_banner():
    W, H, SS = 256, 128, 4
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    card = gradient(W * SS, int(H * SS * .82), BG_TOP, BG_BOT)
    mask = Image.new("L", card.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, card.width - 1, card.height - 1], radius=40, fill=255)
    top = (H * SS - card.height) // 2
    img.paste(card, (0, top), mask)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([6, top + 6, card.width - 7, top + card.height - 7], radius=36, outline=LIGHT, width=10)

    fav = favicon(card.height * 3 // 4 // 16)
    fy = top + (card.height - fav.height) // 2
    img.alpha_composite(shadow(fav, 8), (44 + 8, fy + 10))
    img.alpha_composite(fav, (44, fy))
    d = ImageDraw.Draw(img)
    tx = 44 + fav.width + 36
    d.text((tx, top + 60), "rule34", font=font(130), fill=(255, 255, 255))
    d.text((tx + 6, top + 235), "Browser for 3DS", font=font(46), fill=LIGHT)
    img.resize((W, H), Image.LANCZOS).save(OUT / "banner.png")


def make_jingle():
    rate, notes = 22050, [(523.25, .10), (659.25, .10), (783.99, .10), (1046.5, .28)]
    frames = bytearray()
    for f, dur in notes:
        n = int(rate * dur)
        for i in range(n):
            env = min(1, i / 200) * math.exp(-3.5 * i / n)
            # square-ish tone to match the 8-bit look of the favicon
            v = env * (math.sin(2 * math.pi * f * i / rate) + .25 * math.sin(6 * math.pi * f * i / rate))
            frames += struct.pack("<h", int(v * 8000))
    with wave.open(str(OUT / "banner.wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate); w.writeframes(bytes(frames))


def make_logo3d():
    """Source image for the 3D banner: the favicon on top, a gap, "BROWSER" below
    (tools/blender_banner.py splits them at the gap and voxelizes both; 16 voxels across the
    favicon = one voxel per favicon pixel)."""
    fav = favicon(40)
    f = font(150)
    tw = int(ImageDraw.Draw(fav).textlength("BROWSER", font=f))
    W = max(fav.width, tw) + 40
    img = Image.new("RGBA", (W, fav.height + 120 + 190), (0, 0, 0, 0))
    img.alpha_composite(fav, ((W - fav.width) // 2, 0))
    ImageDraw.Draw(img).text(((W - tw) // 2, fav.height + 120), "BROWSER", font=f, fill=LIGHT + (255,))
    img.save(OUT / "banner_logo_3d.png")


if __name__ == "__main__":
    make_icon(); make_banner(); make_jingle(); make_logo3d()
    print("art written to", OUT)
