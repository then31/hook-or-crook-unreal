"""Rediseño v1, etapa 2: prepara las figuras de los rivales.

Para cada T_Char_<nombre>_Full.png genera en SourceArt/Redesign/Scene/Rivals/:
  T_Rival_<nombre>.png       figura con margen de PAD px y sombra paralela negra horneada
                             (desplazada 48 y desenfoque 72 en unidades de diseño)
  T_Rival_<nombre>_Glow.png  máscara gris del contorno (alfa de la figura desenfocado), para el brillo de objetivo
El código (RivalsUi.inl) asume PAD = 120 a cada lado.
Requiere Pillow y numpy. Uso: python Scripts/generate_rival_figures.py
"""
import os
import numpy as np
from PIL import Image

PAD = 120
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'SourceArt', 'Redesign')
SRC = os.path.join(ROOT, 'Characters')
OUT = os.path.join(ROOT, 'Scene', 'Rivals')
NAMES = ['gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra']
SIZE = (1024, 2048)
DISPLAY_HEIGHT = 1320  # altura típica en pantalla, para pasar las medidas de diseño a píxeles


def box(a, r, axis):
    n = a.shape[axis]
    pad = [(0, 0), (0, 0)]
    pad[axis] = (r + 1, r)
    c = np.cumsum(np.pad(a, pad, mode='edge'), axis=axis, dtype=np.float64)
    hi = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axis)
    lo = np.take(c, np.arange(0, n), axis=axis)
    return ((hi - lo) / (2 * r + 1)).astype(np.float32)


def blur(a, sigma):
    r = max(1, int(round((np.sqrt(12 * sigma * sigma / 3 + 1) - 1) / 2)))
    for _ in range(3):
        a = box(box(a, r, 0), r, 1)
    return a


def main():
    os.makedirs(OUT, exist_ok=True)
    for name in NAMES:
        im = Image.open(os.path.join(SRC, 'T_Char_%s_Full.png' % name)).convert('RGBA')
        w, h = im.size
        px_per_unit = h / DISPLAY_HEIGHT
        canvas = Image.new('RGBA', (w + 2 * PAD, h + 2 * PAD), (0, 0, 0, 0))
        canvas.paste(im, (PAD, PAD))
        arr = np.asarray(canvas, np.float32) / 255
        alpha = arr[..., 3]
        # Sombra: drop-shadow(0 48 72 #000) -> desenfoque gaussiano de sigma 36 unidades
        off = int(round(48 * px_per_unit))
        shadow = np.zeros_like(alpha)
        shadow[off:, :] = alpha[:-off, :]
        shadow = blur(shadow, 36 * px_per_unit)
        out_a = alpha + shadow * (1 - alpha)
        out_rgb = arr[..., :3] * alpha[..., None] / np.maximum(out_a[..., None], 1e-6)
        data = np.dstack([out_rgb, out_a])
        # Se guarda estirada a 1024x2048 (potencia de dos, con mipmaps en Unreal); la proporción real
        # del lienzo con margen se imprime abajo y está en RivalsUi.inl (CanvasAspect).
        Image.fromarray(np.clip(data * 255 + .5, 0, 255).astype(np.uint8), 'RGBA').resize(SIZE, Image.LANCZOS).save(os.path.join(OUT, 'T_Rival_%s.png' % name))
        # Contorno: drop-shadow(0 0 43 rojo) -> alfa desenfocado, más intenso cerca del borde
        glow = blur(alpha, 20 * px_per_unit)
        glow = np.clip(glow * 1.8, 0, 1)
        Image.fromarray(np.clip(glow * 255 + .5, 0, 255).astype(np.uint8), 'L').resize((SIZE[0] // 2, SIZE[1] // 2), Image.LANCZOS).save(os.path.join(OUT, 'T_Rival_%s_Glow.png' % name))
        print('wrote %s canvas=%dx%d aspect=%.4f figure_fraction=%.4f' % (name, canvas.size[0], canvas.size[1], canvas.size[0] / canvas.size[1], h / canvas.size[1]))


if __name__ == '__main__':
    main()
