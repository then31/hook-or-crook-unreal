"""Rediseño v1, etapa 1: genera el ambiente del saloon en dos capas de 3840x2160.

SaloonBackdrop.png  fondo opaco: pared, ventana en arco, luna, montañas y lámparas.
SaloonTable.png     mesa con alfa: sombra superior, madera, paño y línea dorada.

Coordenadas en unidades de diseño de SHookFigmaTable (concepto 1600x900 x 2,4).
Requiere Pillow y numpy (pip install pillow numpy). Uso: python Scripts/generate_saloon_scene.py
"""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

W, H = 3840, 2160
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'SourceArt', 'Redesign', 'Scene')
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
xx += .5
yy += .5


def hexc(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], np.float32) / 255


def ramp(t, stops):
    """stops: [(pos, '#rrggbb' o (r,g,b), alpha)] -> rgb, alpha"""
    t = np.clip(t, 0, 1)
    pos = np.array([s[0] for s in stops], np.float32)
    rgb = np.empty(t.shape + (3,), np.float32)
    cols = [hexc(s[1]) for s in stops]
    alphas = np.array([s[2] for s in stops], np.float32)
    a = np.interp(t, pos, alphas).astype(np.float32)
    for c in range(3):
        # interpolación premultiplicada, como CSS
        pm = np.interp(t, pos, [cols[i][c] * alphas[i] for i in range(len(stops))])
        rgb[..., c] = np.where(a > 1e-6, pm / np.maximum(a, 1e-6), cols[-1][c])
    return rgb, a


def over(dst_rgb, dst_a, src_rgb, src_a):
    src_a = src_a[..., None]
    out_a = src_a + dst_a[..., None] * (1 - src_a)
    out = (src_rgb * src_a + dst_rgb * dst_a[..., None] * (1 - src_a)) / np.maximum(out_a, 1e-6)
    return out, out_a[..., 0]


def ellipse_cov(cx, cy, rx, ry):
    """Cobertura con borde suavizado de 1 unidad."""
    nx, ny = (xx - cx) / rx, (yy - cy) / ry
    k = np.sqrt(nx * nx + ny * ny)
    g = np.sqrt((nx / rx) ** 2 + (ny / ry) ** 2) + 1e-9
    d = (k - 1) * k / g  # distancia aproximada en unidades
    return np.clip(.5 - d, 0, 1)


def arch_sdf(x0, y0, w, h, r):
    """Distancia con signo a un rectángulo con las esquinas superiores redondeadas (radio r = w/2)."""
    cx = x0 + w / 2
    cyc = y0 + r
    dx = np.abs(xx - cx) - (w / 2 - r)
    upper = yy < cyc
    d_round = np.sqrt(np.maximum(dx, 0) ** 2 + (yy - cyc) ** 2 * upper) - r
    d_rect = np.maximum(np.abs(xx - cx) - w / 2, yy - (y0 + h))
    d = np.where(upper, np.maximum(d_round, yy - (y0 + h)), d_rect)
    return d


def _box(a, r, axis):
    n = a.shape[axis]
    pad = [(0, 0), (0, 0)]
    pad[axis] = (r + 1, r)
    c = np.cumsum(np.pad(a, pad, mode='edge'), axis=axis, dtype=np.float64)
    hi = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axis)
    lo = np.take(c, np.arange(0, n), axis=axis)
    return ((hi - lo) / (2 * r + 1)).astype(np.float32)


def blur(mask, sigma):
    """Desenfoque gaussiano aproximado con tres pasadas de caja (sigma en unidades)."""
    r = max(1, int(round((np.sqrt(12 * sigma * sigma / 3 + 1) - 1) / 2)))
    out = np.clip(mask, 0, 1).astype(np.float32)
    for _ in range(3):
        out = _box(_box(out, r, 0), r, 1)
    return out


def poly_cov(points, offset=(0, 0), scale=4):
    img = Image.new('L', (W * scale // 4, H * scale // 4), 0)
    s = scale / 4
    ImageDraw.Draw(img).polygon([((x + offset[0]) * s, (y + offset[1]) * s) for x, y in points], fill=255)
    return np.asarray(img.resize((W, H), Image.LANCZOS), np.float32) / 255 if scale != 4 else np.asarray(img, np.float32) / 255


def backdrop():
    # Fondo: radial-gradient(120% 80% at 50% 0%, #3a1d14, #1c0e0a 55%, #0d0706)
    t = np.sqrt(((xx - W / 2) / (1.2 * W)) ** 2 + (yy / (.8 * H)) ** 2)
    rgb, _ = ramp(t, [(0, '#3a1d14', 1), (.55, '#1c0e0a', 1), (1, '#0d0706', 1)])
    a = np.ones((H, W), np.float32)

    # Ventana en arco: x 1272, y -96, 1296x960, radio 648, marco #2A1710 de 34 y aro exterior #4a2c1a de 10
    x0, y0, w, h, r = 1272, -96, 1296, 960, 648
    d = arch_sdf(x0, y0, w, h, r)
    ring = np.clip(.5 - (d - 10), 0, 1)
    rgb, a = over(rgb, a, np.broadcast_to(hexc('#4a2c1a'), rgb.shape), ring)
    frame = np.clip(.5 - d, 0, 1)
    rgb, a = over(rgb, a, np.broadcast_to(hexc('#2a1710'), rgb.shape), frame)
    inner = np.clip(.5 - (d + 34), 0, 1)
    ty = (yy - (y0 + 34)) / (h - 34)
    irgb, _ = ramp(ty, [(0, '#2b0f12', 1), (.7, '#5a1a17', 1), (1, '#7a2a18', 1)])
    # sombra interior: inset 0 0 144 #000a
    depth = np.clip(-(d + 34), 0, None)
    shade = .67 * np.exp(-(depth / 70.0) ** 2)
    irgb = irgb * (1 - shade[..., None])
    rgb, a = over(rgb, a, irgb, inner)

    # Luna: círculo de 528 en x 1656, y 96 con brillo #C0331F al 40 % (box-shadow 0 0 216 72)
    cx, cy, mr = 1920, 360, 264
    glow = blur(ellipse_cov(cx, cy, mr + 72, mr + 72), 108) * .4
    rgb, a = over(rgb, a, np.broadcast_to(hexc('#c0331f'), rgb.shape), glow)
    gt = np.sqrt((xx - (1656 + 211.2)) ** 2 + (yy - (96 + 211.2)) ** 2) / 448.0
    mrgb, _ = ramp(gt, [(0, '#ff7a4a', 1), (.55, '#d23a22', 1), (1, '#8e1d14', 1)])
    rgb, a = over(rgb, a, mrgb, ellipse_cov(cx, cy, mr, mr))

    # Montañas: silueta #1A0B0A, y 528 a 864
    pts = [(0, 140), (0, 70), (60, 40), (110, 80), (170, 30), (230, 75), (300, 20), (360, 70), (420, 45), (480, 85), (540, 50), (540, 140)]
    mount = poly_cov([(1272 + x * 2.4, 528 + y * 2.4) for x, y in pts], scale=8)
    rgb, a = over(rgb, a, np.broadcast_to(hexc('#1a0b0a'), rgb.shape), mount)

    # Lámparas: radial #FFB35A al 33 % hasta 65 % del radio farthest-corner, 720 de diámetro en x 360 y 2760, y -24
    for lx in (360, 2760):
        lt = np.sqrt((xx - (lx + 360)) ** 2 + (yy - (-24 + 360)) ** 2) / (360 * np.sqrt(2))
        lrgb, la = ramp(lt, [(0, '#ffb35a', .333), (.65, '#ffb35a', 0), (1, '#ffb35a', 0)])
        rgb, a = over(rgb, a, lrgb, la)
    return rgb


def table():
    rgb = np.zeros((H, W, 3), np.float32)
    a = np.zeros((H, W), np.float32)
    # Madera: elipse x -336, y 936, 4512x1968; degradado vertical #5B3420 -> #2E170D
    wx, wy, ww, wh = -336, 936, 4512, 1968
    wood = ellipse_cov(wx + ww / 2, wy + wh / 2, ww / 2, wh / 2)
    # sombra 0 -24 96 #000c sobre lo que queda detrás
    sh = blur(ellipse_cov(wx + ww / 2, wy + wh / 2 - 24, ww / 2, wh / 2), 48) * .8
    rgb, a = over(rgb, a, np.zeros_like(rgb), sh)
    wrgb, _ = ramp((yy - wy) / wh, [(0, '#5b3420', 1), (1, '#2e170d', 1)])
    # leve veta horizontal para que la madera no sea plana
    grain = 1 + .035 * np.sin(yy * .21 + np.sin(xx * .004) * 6) * np.sin(yy * .043)
    wrgb = wrgb * grain[..., None]
    rgb, a = over(rgb, a, wrgb, wood)

    # Paño: 58 de margen -> x -278, y 994, 4396x1852; radial(60% 55% at 50% 40%)
    fx, fy, fw, fh = wx + 58, wy + 58, ww - 116, wh - 116
    felt = ellipse_cov(fx + fw / 2, fy + fh / 2, fw / 2, fh / 2)
    ft = np.sqrt(((xx - (fx + fw * .5)) / (fw * .6)) ** 2 + ((yy - (fy + fh * .4)) / (fh * .55)) ** 2)
    frgb, _ = ramp(ft, [(0, '#6b1c1a', 1), (.55, '#4a1110', 1), (1, '#2a0909', 1)])
    # sombra interior 0 24 96 #000a
    inset = (1 - blur(ellipse_cov(fx + fw / 2, fy + fh / 2 + 24, fw / 2, fh / 2), 48)) * .67
    frgb = frgb * (1 - inset[..., None])
    rgb, a = over(rgb, a, frgb, felt)

    # Línea dorada discontinua #C9973A al 33 % a 72 del borde del paño
    lx, ly, lw, lh = fx + 72, fy + 72, fw - 144, fh - 144
    cx, cy, rx, ry = lx + lw / 2, ly + lh / 2, lw / 2, lh / 2
    scale = 2
    img = Image.new('L', (W * scale, H * scale), 0)
    dr = ImageDraw.Draw(img)
    th = np.linspace(0, 2 * np.pi, 40000)
    px, py = cx + rx * np.cos(th), cy + ry * np.sin(th)
    seg = np.hypot(np.diff(px), np.diff(py))
    s = np.concatenate([[0], np.cumsum(seg)])
    dash, gap = 26, 22
    on = (s % (dash + gap)) < dash
    start = None
    for i in range(len(th)):
        visible = on[i] and -40 < px[i] < W + 40 and -40 < py[i] < H + 40
        if visible and start is None:
            start = i
        if (not visible or i == len(th) - 1) and start is not None:
            pts = [(px[j] * scale, py[j] * scale) for j in range(start, i + 1, 4)]
            if len(pts) > 1:
                dr.line(pts, fill=255, width=5 * scale)
            start = None
    line = np.asarray(img.resize((W, H), Image.LANCZOS), np.float32) / 255 * .333
    rgb, a = over(rgb, a, np.broadcast_to(hexc('#c9973a'), rgb.shape), line)
    return rgb, a


def save(rgb, a, name):
    rng = np.random.default_rng(7)
    noise = (rng.random(rgb.shape, np.float32) - .5) / 255  # dither contra el bandeado
    data = np.clip((rgb + noise) * 255 + .5, 0, 255).astype(np.uint8)
    if a is None:
        Image.fromarray(data, 'RGB').save(os.path.join(OUT, name))
    else:
        alpha = np.clip(a * 255 + .5, 0, 255).astype(np.uint8)
        Image.fromarray(np.dstack([data, alpha]), 'RGBA').save(os.path.join(OUT, name))
    print('wrote', name)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    save(backdrop(), None, 'SaloonBackdrop.png')
    t_rgb, t_a = table()
    save(t_rgb, t_a, 'SaloonTable.png')
