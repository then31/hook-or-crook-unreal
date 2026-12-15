# Rediseño v1, etapa 6: fondos de las pantallas fuera de la mesa (Python + Pillow, fuera de Unreal).
# Escribe SourceArt/Redesign/Screens; Scripts/apply_redesign_screens.py los importa.
#   - T_Menu_Bg: cielo #2A0C0E → #5A1A17 → #1A0807, luna grande a la derecha, lomas y el panel oscuro de la izquierda.
#   - T_Setup_Bg: radial cálido para "Elige tu pistolero", con halo y sombra en el suelo.
#   - T_Victory_Bg: radial rojo, luna detrás del ganador y suelo curvo.
# Coordenadas tomadas de los conceptos de 1600 x 900; se dibuja a 1920 x 1080 (escala 1,2).
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Screens')
W, H, S = 1920, 1080, 1.2


def hexc(h):
    return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], np.float32)


def ramp(t, stops):
    # stops: [(pos, '#rrggbb'), ...]
    out = np.zeros(t.shape + (3,), np.float32)
    for (p0, c0), (p1, c1) in zip(stops, stops[1:]):
        m = (t >= p0) & (t <= p1)
        k = ((t - p0) / max(p1 - p0, 1e-6))[..., None]
        out[m] = (hexc(c0) + (hexc(c1) - hexc(c0)) * k)[m]
    out[t > stops[-1][0]] = hexc(stops[-1][1])
    return out


def to_img(a):
    return Image.fromarray(np.clip(a + .5, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')


def grid():
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    return xx, yy


def radial(cx, cy, rx, ry):
    xx, yy = grid()
    return np.clip(np.sqrt(((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2), 0, 1)


def disc(img, cx, cy, r, stops, fx=0.5, fy=0.5, glow=None):
    # Disco con degradado radial desde (fx, fy) del círculo; glow = (color, alpha, blur).
    if glow:
        g = Image.new('L', img.size, 0)
        ImageDraw.Draw(g).ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
        g = g.filter(ImageFilter.GaussianBlur(glow[2]))
        layer = Image.new('RGBA', img.size, tuple(int(v) for v in hexc(glow[0])) + (0,))
        layer.putalpha(g.point(lambda v: int(v * glow[1])))
        img.alpha_composite(layer)
    xx, yy = grid()
    d = np.sqrt((xx - (cx - r + 2 * r * fx)) ** 2 + (yy - (cy - r + 2 * r * fy)) ** 2) / r
    col = ramp(np.clip(d, 0, 1.5) / 1.0, stops)
    mask = Image.new('L', (W * 2, H * 2), 0)
    ImageDraw.Draw(mask).ellipse(((cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2), fill=255)
    mask = mask.resize((W, H), Image.LANCZOS)
    layer = to_img(col)
    layer.putalpha(mask)
    img.alpha_composite(layer)


def polygon(img, pts, color, ox=0, oy=0):
    layer = Image.new('RGBA', (W * 2, H * 2), (0, 0, 0, 0))
    ImageDraw.Draw(layer).polygon([((x + ox) * S * 2, (y + oy) * S * 2) for x, y in pts], fill=color)
    img.alpha_composite(layer.resize((W, H), Image.LANCZOS))


def menu_bg():
    xx, yy = grid()
    img = to_img(ramp(yy / H, [(0, '2A0C0E'), (.55, '5A1A17'), (1, '1A0807')]))
    disc(img, (820 + 280) * S, (60 + 280) * S, 280 * S, [(0, 'FF8A55'), (.55, 'D23A22'), (1, '8E1D14')], .42, .40, glow=('C0331F', .45, 110))
    polygon(img, [(0, 360), (0, 170), (140, 120), (260, 160), (420, 90), (560, 150), (700, 110), (860, 60), (980, 120), (1120, 80), (1260, 140),
                  (1420, 70), (1600, 130), (1600, 360)], (0x24, 0x0B, 0x09, 255), oy=540)
    polygon(img, [(0, 360), (0, 260), (300, 220), (700, 250), (1000, 210), (1300, 240), (1600, 215), (1600, 360)], (0x12, 0x06, 0x05, 255), oy=540)
    # Panel izquierdo: #120605 al 95 % hasta el 60 % de 720 y luego a transparente.
    t = np.clip((xx / (720 * S) - .6) / .4, 0, 1)
    a = np.where(xx < 720 * S, (1 - t) * .95, 0)[..., None]
    base = np.asarray(img.convert('RGB'), np.float32)
    return Image.fromarray(np.clip(base * (1 - a) + hexc('120605') * a + .5, 0, 255).astype(np.uint8), 'RGB')


def setup_bg():
    t = radial(.35 * W, .30 * H, .70 * W, .90 * H)
    img = to_img(ramp(t, [(0, '3E1A12'), (.7, '160907'), (1, '160907')]))
    # Halo cálido detrás de la figura: radial #FFB35A al 25 % → 0 al 65 %.
    cx, cy, r = (180 + 260) * S, (120 + 260) * S, 260 * S
    d = radial(cx, cy, r, r)
    a = (np.clip(1 - d / .65, 0, 1) * .25)[..., None]
    base = np.asarray(img.convert('RGB'), np.float32)
    img = to_img(base * (1 - a) + hexc('FFB35A') * a)
    shadow = Image.new('L', (W, H), 0)
    ImageDraw.Draw(shadow).ellipse((150 * S, 660 * S, 750 * S, 730 * S), fill=int(255 * .67))
    shadow = shadow.filter(ImageFilter.GaussianBlur(10))
    layer = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    layer.putalpha(shadow)
    img.alpha_composite(layer)
    return img.convert('RGB')


def victory_bg():
    t = radial(.5 * W, .2 * H, .6 * W, .8 * H)
    img = to_img(ramp(t, [(0, '7A2A18'), (.6, '2A0C08'), (1, '0D0504')]))
    # Luna detrás del ganador: radial #FF9A60 → #D23A22 al 60 % → transparente al 72 %.
    cx, cy, r = (520 + 280) * S, (-120 + 280) * S, 280 * S
    xx, yy = grid()
    d = np.sqrt((xx - (cx - r + 2 * r * .45)) ** 2 + (yy - (cy - r + 2 * r * .45)) ** 2) / r
    col = ramp(np.clip(d, 0, 1), [(0, 'FF9A60'), (.6, 'D23A22'), (.72, '8E1D14'), (1, '8E1D14')])
    a = np.clip(1 - (d - .6) / .12, 0, 1)[..., None]
    base = np.asarray(img.convert('RGB'), np.float32)
    img = to_img(base * (1 - a) + col * a)
    layer = Image.new('RGBA', (W * 2, H * 2), (0, 0, 0, 0))
    dr = ImageDraw.Draw(layer)
    pts = [(0, 300), (0, 80)]
    for i in range(1, 41):
        u = i / 40
        x = (1 - u) ** 3 * 0 + 3 * (1 - u) ** 2 * u * 400 + 3 * (1 - u) * u ** 2 * 1200 + u ** 3 * 1600
        y = (1 - u) ** 3 * 80 + 3 * (1 - u) ** 2 * u * 30 + 3 * (1 - u) * u ** 2 * 30 + u ** 3 * 80
        pts.append((x, y))
    pts += [(1600, 300)]
    dr.polygon([(x * S * 2, (y + 640) * S * 2) for x, y in pts], fill=(0x16, 0x08, 0x07, 255))
    img.alpha_composite(layer.resize((W, H), Image.LANCZOS))
    return img.convert('RGB')


def main():
    os.makedirs(OUT, exist_ok=True)
    menu_bg().save(os.path.join(OUT, 'T_Menu_Bg.png'))
    setup_bg().save(os.path.join(OUT, 'T_Setup_Bg.png'))
    victory_bg().save(os.path.join(OUT, 'T_Victory_Bg.png'))
    print('HOC_SCREENS_ART_DONE')


if __name__ == '__main__':
    main()
