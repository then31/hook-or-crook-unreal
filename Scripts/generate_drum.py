"""Rediseño v1, etapa 3: genera las capas del tambor de revólver (mazo de balas).

Tres capas del mismo lienzo (1024 x 1024 = 576 unidades de diseño, disco de 360 al centro):
  T_Drum_Shadow.png  sombra paralela fija (desplazada 34, desenfoque 62; "0 14px 26px" del concepto x 2,4)
  T_Drum.png         el tambor que gira: latón radial, aro interior #6B4A1A y 6 recámaras oscuras de 86
  T_Drum_Shine.png   brillo y sombreado fijos (luz arriba a la izquierda), para que la luz no gire con el tambor
Escribe en SourceArt/Redesign/Scene/Drum/. Requiere Pillow y numpy.
Luego, en el editor: py Scripts/apply_drum.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Scene', 'Drum')
N = 1024
CANVAS = 576.0            # unidades de diseño que cubre el lienzo
PX = N / CANVAS           # píxeles por unidad
R = 180.0                 # radio del disco
SS = 2                    # supermuestreo para bordes suaves

def hexc(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])

def grid(size):
    c = (np.arange(size) + 0.5) / size * CANVAS - CANVAS / 2
    return np.meshgrid(c, c)  # unidades, centro en 0

def coverage(d, edge):
    """d = distancia firmada (negativa dentro), suavizada en 'edge' unidades."""
    return np.clip(0.5 - d / edge, 0, 1)

def blur(a, sigma):
    out = a.copy()
    r = max(1, int(sigma * 1.0))
    for axis in (0, 1):
        for _ in range(3):
            pad = np.pad(out, [(r + 1, r) if i == axis else (0, 0) for i in range(2)], mode='edge')
            cs = np.cumsum(pad, axis=axis)
            if axis == 0:
                out = (cs[2 * r + 1:, :] - cs[:-2 * r - 1, :]) / (2 * r + 1)
            else:
                out = (cs[:, 2 * r + 1:] - cs[:, :-2 * r - 1]) / (2 * r + 1)
    return out

def ramp(t, stops):
    t = np.clip(t, 0, 1)
    out = np.zeros(t.shape + (3,))
    for (t0, c0), (t1, c1) in zip(stops[:-1], stops[1:]):
        m = (t >= t0) & (t <= t1)
        f = ((t - t0) / max(t1 - t0, 1e-6))[m][:, None]
        out[m] = c0 * (1 - f) + c1 * f
    return out

def save(rgb, a, name):
    img = np.dstack([np.clip(rgb, 0, 1), np.clip(a, 0, 1)])
    im = Image.fromarray((img * 255 + 0.5).astype(np.uint8), 'RGBA')
    im = im.resize((N, N), Image.LANCZOS) if im.size[0] != N else im
    im.save(os.path.join(OUT, name))
    print('wrote', name)

def main():
    os.makedirs(OUT, exist_ok=True)
    S = N * SS
    X, Y = grid(S)
    edge = 1.2 / (PX * SS) * 2
    dist = np.hypot(X, Y)
    disc = coverage(dist - R, edge)

    # Sombra: disco desplazado 34 hacia abajo, desenfocado 62 (como box-shadow 0 14px 26px #000c).
    sh = coverage(np.hypot(X, Y - 34) - R, edge)
    sh = blur(sh, 62 / 2 * PX * SS / 1.0)
    save(np.zeros(sh.shape + (3,)), sh * 0.8, 'T_Drum_Shadow.png')

    # Tambor: latón radial centrado (la luz direccional va en la capa fija).
    t = dist / R
    rgb = ramp(t, [(0, hexc('C99A50')), (0.55, hexc('A77A2C')), (1.0, hexc('5E3F14'))])
    # Grano radial muy suave para que se note el giro.
    ang = np.arctan2(Y, X)
    rgb *= (1 + 0.018 * np.sin(ang * 46) * np.clip((t - 0.25) / 0.5, 0, 1))[..., None]
    # Aro interior #6B4A1A de 14 junto al borde (inset 0 0 0 6px del concepto).
    ring = coverage(dist - R, edge) * (1 - coverage(dist - (R - 14), edge))
    rgb = rgb * (1 - ring[..., None]) + hexc('6B4A1A') * ring[..., None]
    # Seis recámaras de 86 a 113 del centro, con sombra interior arriba (inset 0 3px 6px #000).
    for i in range(6):
        a = -np.pi / 2 + i * np.pi / 3
        cx, cy = 113 * np.cos(a), 113 * np.sin(a)
        d = np.hypot(X - cx, Y - cy)
        hole = coverage(d - 43, edge)
        lip = coverage(d - 47, edge) * (1 - hole)
        rgb = rgb * (1 - lip[..., None] * 0.45) + hexc('3A2610') * lip[..., None] * 0.45
        inner = np.clip(1 - (Y - cy + 43) / 30, 0, 1) * hole  # oscurece el borde superior
        col = hexc('120805') * (1 - 0.6 * inner[..., None])
        rgb = rgb * (1 - hole[..., None]) + col * hole[..., None]
    save(rgb, disc, 'T_Drum.png')

    # Brillo fijo: luz cálida arriba a la izquierda (radial del concepto en 40 % / 35 %) y borde inferior derecho en sombra.
    lx, ly = -0.2 * R, -0.3 * R
    l = np.hypot(X - lx, Y - ly) / (R * 1.05)
    glow = np.clip(1 - l, 0, 1) ** 1.8 * 0.38
    shade = np.clip((X * 0.45 + Y * 0.9) / R - 0.25, 0, 1) ** 1.3 * 0.45
    rgb = np.zeros(X.shape + (3,))
    alpha = np.maximum(glow, shade)
    w = glow / np.maximum(alpha, 1e-4)
    rgb = hexc('FFE3A0') * w[..., None] + hexc('1A0C04') * (1 - w)[..., None]
    save(rgb, alpha * disc, 'T_Drum_Shine.png')

if __name__ == '__main__':
    main()
