"""Draws the port's own pictures: the launcher background, the exe icon and the Android icons.

Everything here is drawn from code (no picture of the original game is used), so the result may go into the repo and the
releases. It only resembles the game's mood: four round, fuzzy little creatures (yellow, red, blue, green) on a sunny
island at dusk.

usage: python tools/make_art.py [out, default: art/ in the repo]
writes <out>/launcher_scene.bmp, <out>/fury.ico, <out>/android/res/mipmap-*/..., <out>/icon.png
Needs Pillow. The same seed gives the same pictures."""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'art')


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def vgrad(w, h, stops):
    """A vertical gradient through (position 0..1, colour) stops."""
    im = Image.new('RGB', (w, h))
    d = ImageDraw.Draw(im)
    for y in range(h):
        t = y / max(1, h - 1)
        for i in range(len(stops) - 1):
            if stops[i][0] <= t <= stops[i + 1][0]:
                c = lerp(stops[i][1], stops[i + 1][1], (t - stops[i][0]) / max(1e-6, stops[i + 1][0] - stops[i][0]))
                break
        d.line((0, y, w, y), fill=c)
    return im


def add(base, light):
    """Additive light over an RGB picture."""
    from PIL import ImageChops
    return ImageChops.add(base, light)


def glow(size, cx, cy, r, colour, blur):
    im = Image.new('RGB', size)
    ImageDraw.Draw(im).ellipse((cx - r, cy - r, cx + r, cy + r), fill=colour)
    return im.filter(ImageFilter.GaussianBlur(blur))


# ---------------------------------------------------------------- a fuzzy ball (own design)
COLOURS = {
    'yellow': ((255, 214, 60), (200, 120, 10), (255, 246, 170)),
    'red': ((236, 70, 50), (130, 20, 20), (255, 170, 140)),
    'blue': ((70, 140, 245), (20, 50, 150), (180, 220, 255)),
    'green': ((90, 205, 70), (25, 110, 30), (200, 250, 170)),
}


def furball(r, colour, look=(0.3, 0.1), mood='grin', seed=1, feet=True):
    """One creature on a transparent layer, drawn at 4x and shrunk (smooth edges). r = body radius in output pixels."""
    rnd = random.Random(seed)
    S = 4
    R = r * S
    size = int(R * 3.0)
    c = size / 2
    body = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    base, dark, light = COLOURS[colour]
    if feet:                                            # two round feet under the body
        for fx in (-0.42, 0.42):
            x, y = c + fx * R, c + 0.92 * R
            d.ellipse((x - 0.36 * R, y - 0.18 * R, x + 0.36 * R, y + 0.2 * R), fill=dark + (255,))
            d.ellipse((x - 0.3 * R, y - 0.17 * R, x + 0.3 * R, y + 0.1 * R), fill=base + (255,))
    # the fur: many short spikes all around, in three layers from dark to light
    for layer, (col, grow) in enumerate(((dark, 1.16), (base, 1.08), (light, 0.0))):
        if grow == 0.0:
            break
        pts = []
        n = 70
        for i in range(n * 2):
            a = i / (n * 2) * math.tau
            rr = R * (grow + (0.10 * rnd.random() if i % 2 == 0 else -0.06))
            pts.append((c + math.cos(a) * rr, c + math.sin(a) * rr))
        d.polygon(pts, fill=col + (255,))
    # the body with a soft light from the upper left
    shade = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    sd = ImageDraw.Draw(shade)
    steps = 24
    for i in range(steps):
        t = i / (steps - 1)
        rr = R * (1.0 - 0.75 * t)
        ox, oy = -0.28 * R * t, -0.3 * R * t
        sd.ellipse((c + ox - rr, c + oy - rr, c + ox + rr, c + oy + rr), fill=lerp(base, light, t * 0.8) + (255,))
    body = Image.alpha_composite(body, shade)
    d = ImageDraw.Draw(body)
    # fur strokes over the body
    for i in range(160):
        a = rnd.random() * math.tau
        rr = R * (0.55 + 0.45 * rnd.random())
        x, y = c + math.cos(a) * rr, c + math.sin(a) * rr
        L = R * 0.12
        d.line((x, y, x + math.cos(a) * L, y + math.sin(a) * L), fill=(dark if rnd.random() < 0.5 else light) + (150,), width=max(1, int(S * 0.6)))
    # eyes: two big white ovals close together, pupils looking at `look`
    lx, ly = look
    for ex in (-0.3, 0.3):
        x, y = c + ex * R + lx * 0.1 * R, c - 0.18 * R
        d.ellipse((x - 0.26 * R, y - 0.34 * R, x + 0.26 * R, y + 0.3 * R), fill=(25, 15, 20, 255))
        d.ellipse((x - 0.22 * R, y - 0.3 * R, x + 0.22 * R, y + 0.26 * R), fill=(255, 255, 255, 255))
        px, py = x + lx * 0.1 * R, y + ly * 0.12 * R
        d.ellipse((px - 0.1 * R, py - 0.12 * R, px + 0.1 * R, py + 0.12 * R), fill=(20, 15, 25, 255))
        d.ellipse((px - 0.04 * R, py - 0.09 * R, px + 0.0 * R, py - 0.04 * R), fill=(255, 255, 255, 255))
        # a determined brow
        bx = 1 if ex < 0 else -1
        d.line((x - 0.26 * R, y - 0.36 * R - bx * 0.06 * R, x + 0.26 * R, y - 0.36 * R + bx * 0.06 * R), fill=dark + (255,), width=int(0.09 * R))
    # the mouth
    my = c + 0.32 * R
    if mood == 'grin':
        d.chord((c - 0.42 * R, my - 0.25 * R, c + 0.42 * R, my + 0.3 * R), 0, 180, fill=(70, 10, 20, 255))
        d.chord((c - 0.36 * R, my - 0.2 * R, c + 0.36 * R, my + 0.12 * R), 0, 180, fill=(255, 255, 255, 255))
    elif mood == 'oh':
        d.ellipse((c - 0.13 * R, my - 0.1 * R, c + 0.13 * R, my + 0.2 * R), fill=(70, 10, 20, 255))
    else:
        d.arc((c - 0.3 * R, my - 0.3 * R, c + 0.3 * R, my + 0.12 * R), 20, 160, fill=(70, 10, 20, 255), width=int(0.08 * R))
    return body.resize((size // S, size // S), Image.LANCZOS)


def paste(dst, src, cx, cy):
    dst.alpha_composite(src, (int(cx - src.width / 2), int(cy - src.height / 2)))


# ---------------------------------------------------------------- the launcher background
def scene(W=800, H=500):
    random.seed(1993)
    im = vgrad(W, H, [(0, (34, 20, 72)), (0.35, (110, 40, 120)), (0.58, (250, 120, 80)), (0.62, (255, 190, 110)), (1, (255, 190, 110))])
    d = ImageDraw.Draw(im)
    for i in range(120):                                # stars in the upper sky
        x, y = random.random() * W, random.random() * H * 0.33
        b = random.randint(120, 255)
        d.point((x, y), fill=(b, b, min(255, b + 30)))
    im = add(im, glow(im.size, W * 0.68, H * 0.56, 70, (255, 170, 60), 50))
    d = ImageDraw.Draw(im)
    d.ellipse((W * 0.68 - 46, H * 0.56 - 46, W * 0.68 + 46, H * 0.56 + 46), fill=(255, 226, 140))
    # clouds: soft piles of circles
    cl = Image.new('RGBA', im.size, (0, 0, 0, 0))
    cd = ImageDraw.Draw(cl)
    for cx, cy, s in ((120, 120, 1.0), (560, 80, 0.8), (380, 190, 0.7), (720, 200, 0.9)):
        for i in range(9):
            r = (22 + random.random() * 22) * s
            x, y = cx + (random.random() - 0.5) * 120 * s, cy + (random.random() - 0.5) * 22 * s
            cd.ellipse((x - r, y - r, x + r, y + r), fill=(255, 200, 220, 120))
    im = Image.alpha_composite(im.convert('RGBA'), cl.filter(ImageFilter.GaussianBlur(5)))
    d = ImageDraw.Draw(im)
    horizon = int(H * 0.62)
    # the sea with the sun's reflection
    for y in range(horizon, H):
        t = (y - horizon) / (H - horizon)
        d.line((0, y, W, y), fill=lerp((90, 60, 150), (30, 30, 90), t))
    for i in range(60):
        y = horizon + 4 + i * 2.2
        w = 70 - i * 0.6 + random.random() * 20
        d.line((W * 0.68 - w / 2, y, W * 0.68 + w / 2, y), fill=(255, 200, 120))
    # distant mountains, lit from the sun
    def ridge(base, amp, seed, col, top=None):
        rnd = random.Random(seed)
        pts = [(0, H)]
        ph = [rnd.random() * 6 for _ in range(3)]
        for x in range(0, W + 8, 8):
            y = base - amp * (0.55 * math.sin(x / 90 + ph[0]) + 0.3 * math.sin(x / 37 + ph[1]) + 0.15 * math.sin(x / 13 + ph[2]))
            pts.append((x, y))
        pts.append((W, H))
        d.polygon(pts, fill=col)
    ridge(horizon - 10, 50, 3, (120, 60, 120))
    # the island: sand, then two green hills
    d.ellipse((-140, horizon + 20, W * 0.75, H + 260), fill=(240, 200, 120))
    ridge(horizon + 58, 26, 7, (60, 150, 70))
    ridge(horizon + 96, 18, 11, (40, 120, 55))
    d.ellipse((W * 0.5, horizon + 110, W + 200, H + 220), fill=(50, 135, 60))
    # little flowers and grass tufts
    for i in range(90):
        x, y = random.random() * W, horizon + 80 + random.random() * (H - horizon - 80)
        if random.random() < 0.3:
            col = random.choice([(255, 240, 120), (255, 140, 160), (255, 255, 255)])
            d.ellipse((x - 2, y - 2, x + 2, y + 2), fill=col)
        else:
            d.line((x, y, x - 2, y - 7), fill=(90, 190, 90), width=2)
            d.line((x, y, x + 2, y - 6), fill=(90, 190, 90), width=2)
    # the four creatures
    paste(im, furball(52, 'yellow', look=(0.6, 0.2), mood='grin', seed=3), W * 0.24, H * 0.80)
    paste(im, furball(38, 'red', look=(0.8, -0.3), mood='grin', seed=5), W * 0.44, H * 0.66)
    paste(im, furball(34, 'blue', look=(-0.7, 0.4), mood='oh', seed=7), W * 0.86, H * 0.74)
    paste(im, furball(30, 'green', look=(-0.5, -0.8), mood='smile', seed=9), W * 0.63, H * 0.55)
    return im.convert('RGB')


def save_bmp(im, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path, 'BMP')


# ---------------------------------------------------------------- the icon
def icon(size=512):
    S = size
    bg = vgrad(S, S, [(0, (70, 35, 120)), (0.6, (200, 80, 110)), (1, (255, 170, 80))]).convert('RGBA')
    paste(bg, furball(int(S * 0.3), 'yellow', look=(0.5, 0.2), mood='grin', seed=3, feet=False), S / 2, S * 0.52)
    mask = Image.new('L', (S * 4, S * 4), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, S * 4 - 1, S * 4 - 1), radius=S * 4 * 0.2, fill=255)
    bg.putalpha(mask.resize((S, S), Image.LANCZOS))
    return bg


def foreground(size):
    """The adaptive icon's front layer: the creature in the middle 72/108, the rest transparent."""
    im = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    paste(im, furball(int(size * 0.2), 'yellow', look=(0.5, 0.2), mood='grin', seed=3, feet=False), size / 2, size * 0.52)
    return im


def logo(W=640, H=360):
    """The port's own name, OpenFury, on black (the launchers make black see-through): "Open" in white, "Fury" big in a warm
    gradient with a purple outline, and a yellow creature jumping over it."""
    from PIL import ImageFont
    fonts = os.path.join(os.environ.get('WINDIR', 'C:/Windows'), 'Fonts')
    S = 2                                               # drawn at 2x, shrunk at the end
    im = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 255))
    big = ImageFont.truetype(os.path.join(fonts, 'seguibl.ttf'), 190 * S)
    small = ImageFont.truetype(os.path.join(fonts, 'seguibl.ttf'), 84 * S)

    def text_layer(t, font, xy, fill_top, fill_bottom, outline, ow):
        mask = Image.new('L', im.size, 0)
        ImageDraw.Draw(mask).text(xy, t, font=font, fill=255, anchor='ms')
        out = mask.filter(ImageFilter.GaussianBlur(ow * 0.5)).point(lambda v: min(255, v * 16))   # a round outline
        x0, y0, x1, y1 = mask.getbbox()
        grad = vgrad(im.width, y1 - y0 + 2, [(0, fill_top), (1, fill_bottom)])
        col = Image.new('RGB', im.size, fill_bottom)
        col.paste(grad, (0, y0))
        layer = Image.new('RGBA', im.size, outline + (255,))
        layer.putalpha(out)
        im.alpha_composite(layer)
        body = col.convert('RGBA')
        body.putalpha(mask)
        im.alpha_composite(body)
        # a light rim at the top of the letters
        shine = Image.new('RGBA', im.size, (255, 255, 230, 0))
        sm = ImageChops_sub(mask, mask.transform(mask.size, Image.AFFINE, (1, 0, 0, 0, 1, -5 * S)))
        shine.putalpha(sm.point(lambda v: v * 0.7))
        im.alpha_composite(shine)

    text_layer('Open', small, (W * S * 0.40, H * S * 0.30), (255, 255, 255), (200, 210, 240), (110, 50, 160), 7 * S)
    text_layer('Fury', big, (W * S * 0.5, H * S * 0.75), (255, 236, 90), (255, 110, 30), (110, 40, 150), 11 * S)
    paste(im, furball(int(58 * S), 'yellow', look=(-0.6, 0.5), mood='grin', seed=3), W * S * 0.79, H * S * 0.22)
    return im.convert('RGB').resize((W, H), Image.LANCZOS)


def ImageChops_sub(a, b):
    from PIL import ImageChops
    return ImageChops.subtract(a, b)


def main():
    save_bmp(scene(), os.path.join(OUT, 'launcher_scene.bmp'))
    lg = logo()
    save_bmp(lg, os.path.join(OUT, 'launcher_logo.bmp'))
    ic = icon(512)
    ic.save(os.path.join(OUT, 'icon.png'))
    ic.save(os.path.join(OUT, 'fury.ico'), sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    res = os.path.join(OUT, 'android', 'res')
    for name, s in (('mdpi', 48), ('hdpi', 72), ('xhdpi', 96), ('xxhdpi', 144), ('xxxhdpi', 192)):
        dd = os.path.join(res, 'mipmap-' + name)
        os.makedirs(dd, exist_ok=True)
        ic.resize((s, s), Image.LANCZOS).save(os.path.join(dd, 'ic_launcher.png'))
        foreground(s * 108 // 48).save(os.path.join(dd, 'ic_launcher_foreground.png'))
    a = os.path.join(res, 'mipmap-anydpi-v26')
    os.makedirs(a, exist_ok=True)
    with open(os.path.join(a, 'ic_launcher.xml'), 'w') as f:
        f.write('<?xml version="1.0" encoding="utf-8"?>\n<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">\n'
                '    <background android:drawable="@color/ic_launcher_background"/>\n    <foreground android:drawable="@mipmap/ic_launcher_foreground"/>\n</adaptive-icon>\n')
    v = os.path.join(res, 'values')
    os.makedirs(v, exist_ok=True)
    with open(os.path.join(v, 'ic_launcher_colors.xml'), 'w') as f:
        f.write('<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <color name="ic_launcher_background">#6A2E78</color>\n</resources>\n')
    print('written:', OUT)


main()
