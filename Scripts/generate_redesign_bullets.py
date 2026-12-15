# Rediseño v1: estilo nuevo de las cartas de bala, a juego con las cartas de acción de la etapa 4.
# Se ejecuta fuera de Unreal (Python + Pillow).
#   python generate_redesign_bullets.py --preview   -> muestras de Eat Lead! y @#$%! en Saved/Screenshots
#   python generate_redesign_bullets.py             -> las 10 balas en SourceArt/Redesign/Bullets
#   Después, en la consola del editor: py Scripts/apply_redesign_bullets.py
# Diseño:
#   - Carta de mesa (revelación 3D y descarte "Última"): 360 x 504 de diseño, arte a sangre, borde de 10 con el
#     color de la categoría, radio 24, franja oscura ABAJO con el nombre (Pirata One) y la categoría (Barlow 700
#     espaciado). Las balas se ven enteras, por eso el rótulo va abajo (en la mano va arriba porque se corta).
#     Arriba a la derecha, una ficha de latón con dos balas: dice "esto es una bala" de un vistazo.
#   - Cara grande (ventana de defensa, duelo de espectador, explorador): la misma carta a 768 x 1056 con el
#     efecto debajo de la categoría y el brillo del color de la categoría en el margen de 80 (misma geometría
#     que T_BulletFace_XX, así que el código no cambia).
import os
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = r'C:\WORK\Board Games\Hook or Crook\by my assets - new\new_images'
FONTS = os.path.join(ROOT, 'Content', 'HookOrCrook', 'Fonts')
OUT = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Bullets')
SHOTS = os.path.join(ROOT, 'Saved', 'Screenshots')
OLD = os.path.join(ROOT, 'SourceArt', 'BulletMini')

# Categorías: (rótulo, color del borde, color del rótulo y del brillo).
CAT = {
    'normal': ('DAÑO NORMAL', (0xA8, 0x32, 0x1F), (0xE0, 0x56, 0x3F)),
    'pierce': ('DAÑO PERFORANTE', (0x6E, 0x1A, 0x2E), (0xE0, 0x5A, 0x7A)),
    'global': ('DAÑO INEVITABLE', (0xB4, 0x47, 0x1A), (0xFF, 0x8A, 0x3A)),
    'state': ('ESTADO', (0x2F, 0x6E, 0x8E), (0x7F, 0xD3, 0xFF)),
    'heal': ('CURACIÓN', (0x2E, 0x7A, 0x44), (0x4F, 0xBF, 0x6A)),
    'miss': ('SIN EFECTO', (0x5A, 0x4A, 0x38), (0xC9, 0xB3, 0x91)),
    'draw': ('ROBAR CARTA', (0x8A, 0x6A, 0x2A), (0xE8, 0xB8, 0x4A)),
    'discard': ('DESCARTAR CARTA', (0x5E, 0x40, 0x72), (0xB9, 0x8A, 0xE0)),
}
# Mismo orden que BulletCardInfo.h.
BULLETS = [
    ('Eat Lead!', 'Eat Lead!.jpg', 'normal', 'El objetivo recibe 1 daño normal.'),
    ('To the Bone!', 'To the Bone!.jpg', 'pierce', 'El objetivo recibe 1 daño perforante. No se puede bloquear.'),
    ('@#$%!', '@#$%!.jpg', 'global', 'Todos reciben 1 daño inevitable, salvo los congelados.'),
    ('Bite the Dust!', 'Bite the Dust!.jpg', 'normal', '1 daño normal. Si lo recibe, ese jugador elige a otro para recibir 1 daño.'),
    ('Rattlesnake!', 'Rattlesnake!.jpg', 'normal', '1 daño normal. Quien lo recibe queda envenenado.'),
    ('Freeze!', 'Freeze!.jpg', 'state', 'El objetivo queda congelado.'),
    ('Lucky Break!', 'Lucky Break!.jpg', 'heal', 'El objetivo cura 1 herida.'),
    ('Miss!', 'Miss!.jpg', 'miss', 'El disparo falla. Sin efecto.'),
    ('Reload!', 'Reload!.jpg', 'draw', 'El objetivo roba 1 carta de acción.'),
    ('Shocker!', 'Shocker!.jpg', 'discard', 'El objetivo descarta 1 carta de acción.'),
]
TAB, WHITE = (0x14, 0x16, 0x19), (0xFF, 0xFF, 0xFF)  # negro y blanco de las cartas originales


def font(name, px):
    return ImageFont.truetype(os.path.join(FONTS, name), int(round(px)))


def rounded_mask(size, radius):
    m = Image.new('L', (size[0] * 4, size[1] * 4), 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, size[0] * 4 - 1, size[1] * 4 - 1), radius * 4, fill=255)
    return m.resize(size, Image.LANCZOS)


def cover(img, size, focus_y=0.5):
    iw, ih = img.size
    scale = max(size[0] / iw, size[1] / ih)
    nw, nh = int(round(iw * scale)), int(round(ih * scale))
    img = img.resize((nw, nh), Image.LANCZOS)
    x = (nw - size[0]) // 2
    y = int(round((nh - size[1]) * focus_y))
    return img.crop((x, y, x + size[0], y + size[1]))


def wrap(draw, text, fnt, width):
    lines, line = [], ''
    for word in text.split():
        nxt = (line + ' ' + word).strip()
        if line and draw.textlength(nxt, font=fnt) > width:
            lines.append(line)
            line = word
        else:
            line = nxt
    if line:
        lines.append(line)
    return lines


def spaced(draw, xy, text, fnt, fill, spacing):
    x, y = xy
    for ch in text:
        draw.text((x, y), ch, font=fnt, fill=fill)
        x += draw.textlength(ch, font=fnt) + spacing


def bullet_badge(size):
    """Ficha negra con dos balas blancas, como la marca de las balas originales (blanco y negro por contraste)."""
    w, h = size
    badge = Image.new('RGBA', size, (0, 0, 0, 0))
    badge.paste(Image.new('RGBA', size, TAB + (255,)), (0, 0), rounded_mask(size, int(h * 0.28)))
    d = ImageDraw.Draw(badge)
    # Cada bala: punta ojival, vaina y una ranura negra entre las dos.
    bw = w * 0.16
    top, shoulder, bottom = h * 0.16, h * 0.46, h * 0.84
    for cx in (w * 0.37, w * 0.63):
        x0, x1 = cx - bw / 2, cx + bw / 2
        tip = [(cx, top)]
        for k in range(1, 9):
            t = k / 8.0
            tip.append((cx + (bw / 2) * (1 - (1 - t) ** 2), top + (shoulder - top) * t))
        ogive = tip + [(x1, shoulder), (x0, shoulder)] + [(2 * cx - px, py) for px, py in reversed(tip[1:])]
        d.polygon(ogive, fill=WHITE)
        d.rectangle((x0, shoulder + h * 0.05, x1, bottom), fill=WHITE)
    return badge


_ICONS = {}


def effect_icons(index):
    """Iconos de efecto de la carta original (SourceArt/BulletMini, esquina inferior izquierda), como máscaras blancas.

    Devuelve (principal, secundario o None, None). El secundario es la burbuja de Bite the Dust!, Rattlesnake! y Freeze!.
    Las zonas son fijas (todas las cartas originales comparten maqueta): el icono principal en x 15–93, y 308–375
    y la burbuja con centro (105, 295) y radio 24, en píxeles de la carta de 280 x 400."""
    if index in _ICONS:
        return _ICONS[index]
    src = np.asarray(Image.open(os.path.join(OLD, 'Bullet_%02d.png' % index)).convert('RGB')).astype(np.int16)
    mx, mn = src.max(2), src.min(2)
    white = np.clip((mn - 110) / 110.0, 0, 1) * ((mx - mn) < 40)

    def take(x0, y0, x1, y1, circle=None):
        m = white[y0:y1, x0:x1].copy()
        if circle:
            yy, xx = np.mgrid[y0:y1, x0:x1]
            m *= ((xx - circle[0]) ** 2 + (yy - circle[1]) ** 2) <= circle[2] ** 2
        ys, xs = np.nonzero(m > 0.25)
        cx, cy = (xs.min() + xs.max()) / 2, (ys.min() + ys.max()) / 2
        half = int(max(xs.max() - xs.min(), ys.max() - ys.min()) / 2 / 0.86) + 2
        a = np.zeros((2 * half, 2 * half))
        oy, ox = int(cy - half), int(cx - half)
        h, w = m.shape
        sy0, sx0, sy1, sx1 = max(0, oy), max(0, ox), min(h, oy + 2 * half), min(w, ox + 2 * half)
        a[sy0 - oy:sy1 - oy, sx0 - ox:sx1 - ox] = m[sy0:sy1, sx0:sx1]
        return a

    main = take(15, 308, 93, 375)
    sub = take(78, 268, 132, 322, (105, 295, 24)) if index in (3, 4, 5) else None
    _ICONS[index] = (main, sub, None)
    return _ICONS[index]

def icon_layer(mask, px):
    """Máscara blanca reescalada a px con bordes nítidos (se agranda y se vuelve a contrastar)."""
    img = Image.fromarray((mask * 255).astype(np.uint8)).resize((px, px), Image.LANCZOS)
    a = np.asarray(img).astype(np.float32) / 255.0
    a = np.clip((a - 0.5) * 2.6 + 0.5, 0, 1)
    layer = Image.new('RGBA', (px, px), WHITE + (0,))
    layer.putalpha(Image.fromarray((a * 255).astype(np.uint8)))
    return layer


def effect_tab(index, size):
    """Ficha negra del efecto (como la esquina de la carta original) con su burbuja si la tiene."""
    main_a, sub_a, rel = effect_icons(index)
    bub = int(size * 0.62)
    pad = bub // 2 if sub_a is not None else 0
    out = Image.new('RGBA', (size + pad, size + pad), (0, 0, 0, 0))
    out.paste(Image.new('RGBA', (size, size), TAB + (255,)), (0, pad), rounded_mask((size, size), int(size * 0.22)))
    icon = icon_layer(main_a, int(size * 0.84))
    out.alpha_composite(icon, ((size - icon.width) // 2, pad + (size - icon.height) // 2))
    if sub_a is not None:
        cx, cy = size - bub * 0.18, pad + bub * 0.18
        m = Image.new('L', (bub * 4, bub * 4), 0)
        ImageDraw.Draw(m).ellipse((0, 0, bub * 4 - 1, bub * 4 - 1), fill=255)
        disk = Image.new('RGBA', (bub, bub), TAB + (255,))
        out.paste(disk, (int(cx - bub / 2), int(cy - bub / 2)), m.resize((bub, bub), Image.LANCZOS))
        si = icon_layer(sub_a, int(bub * 0.86))
        out.alpha_composite(si, (int(cx - si.width / 2), int(cy - si.height / 2)))
    return out, pad

def card(index, W, H, scale, with_effect):
    """Carta de bala: W x H px; scale = px por unidad de diseño de la carta de mesa."""
    name, art_file, cat, effect = BULLETS[index]
    label, edge, accent = CAT[cat]
    B, R = int(10 * scale), int(24 * scale)
    inner_size = (W - 2 * B, H - 2 * B)
    art = cover(Image.open(os.path.join(ART, art_file)).convert('RGB'), inner_size, 0.3).convert('RGBA')
    d = ImageDraw.Draw(art)
    pad = 20 * scale
    name_px, type_px, eff_px = 50 * scale, 30 * scale, 26 * scale
    fname = font('PirataOne-Regular.ttf', name_px)
    while d.textlength(name, font=fname) > inner_size[0] - 2 * pad - 70 * scale and name_px > 36 * scale:
        name_px -= 1
        fname = font('PirataOne-Regular.ttf', name_px)
    ftype = font('BarlowCondensed-Bold.ttf', type_px)
    feff = font('BarlowCondensed-SemiBold.ttf', eff_px)
    eff_lines = wrap(d, effect, feff, inner_size[0] - 2 * pad) if with_effect else []
    text_h = name_px * 1.02 + 6 * scale + type_px * 1.15 + (10 * scale + len(eff_lines) * eff_px * 1.2 if eff_lines else 0) + pad
    strip_h = int(text_h + 70 * scale)
    ramp = np.clip((np.arange(strip_h) / (strip_h * 0.42)), 0, 1) * 0.95 * 255
    strip = Image.new('RGBA', (inner_size[0], strip_h), (0x0D, 0x06, 0x04, 0))
    strip.putalpha(Image.fromarray(np.repeat(ramp.astype(np.uint8)[:, None], inner_size[0], 1), 'L'))
    art.alpha_composite(strip, (0, inner_size[1] - strip_h))
    y = inner_size[1] - text_h
    d.text((pad, y - name_px * 0.14), name, font=fname, fill=(0xFF, 0xF4, 0xDE))
    y += name_px * 1.02 + 6 * scale
    spaced(d, (pad, y), label, ftype, accent, 1.5 * 2.4 * scale / 2)
    y += type_px * 1.15 + 10 * scale
    for line in eff_lines:
        d.text((pad, y), line, font=feff, fill=(0xF3, 0xD9, 0xB8))
        y += eff_px * 1.2
    # Icono de efecto en blanco y negro, encima del nombre a la izquierda (donde estaba en la carta original).
    tab, tab_pad = effect_tab(index, int(78 * scale))
    name_top = inner_size[1] - text_h - name_px * 0.14
    art.alpha_composite(tab, (int(pad - 4 * scale), int(name_top - tab.height - 2 * scale)))
    badge = bullet_badge((int(74 * scale), int(52 * scale)))
    art.alpha_composite(badge, (int(inner_size[0] - badge.width - 14 * scale), int(14 * scale)))
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    out.paste(Image.new('RGBA', (W, H), edge + (255,)), (0, 0), rounded_mask((W, H), R))
    out.paste(art, (B, B), rounded_mask(inner_size, R - B))
    return out, accent


def table_card(index):
    """Carta de mesa (360 x 514 de diseño, la proporción 0,7 de la carta 3D), dibujada al doble."""
    return card(index, 720, 1028, 2.0, False)[0]


def big_face(index):
    """Cara grande: 768 x 1056 con margen de 80 para el brillo del color de la categoría (como T_BulletFace_XX)."""
    W, H, M = 768, 1056, 80
    face, accent = card(index, W, H, W / 360.0, True)
    out = Image.new('RGBA', (W + 2 * M, H + 2 * M), (0, 0, 0, 0))
    glow = Image.new('L', out.size, 0)
    ImageDraw.Draw(glow).rounded_rectangle((M - 8, M - 8, M + W + 8, M + H + 8), 60, fill=255)
    glow = glow.filter(ImageFilter.GaussianBlur(44))
    layer = Image.new('RGBA', out.size, accent + (0,))
    layer.putalpha(glow.point(lambda v: int(v * 0.75)))
    out.alpha_composite(layer)
    out.alpha_composite(face, (M, M))
    return out


def preview():
    """Hoja de muestra: por cada bala, la carta de mesa vieja, la nueva y la cara grande nueva sobre el paño."""
    bg = (0x3A, 0x14, 0x10)
    sheet = Image.new('RGB', (2400, 1500), bg)
    d = ImageDraw.Draw(sheet)
    title = font('PirataOne-Regular.ttf', 64)
    small = font('BarlowCondensed-SemiBold.ttf', 34)
    d.text((60, 30), 'Cartas de bala: propuesta', font=title, fill=(0xF3, 0xE6, 0xCF))
    x = 60
    for index in (0, 2):
        old = Image.open(os.path.join(OLD, 'Bullet_%02d.png' % index)).convert('RGBA').resize((350, 500), Image.LANCZOS)
        new = table_card(index).resize((350, 490), Image.LANCZOS)
        face = big_face(index)
        face = face.resize((int(face.width * 0.62), int(face.height * 0.62)), Image.LANCZOS)
        y0 = 190
        d.text((x, y0 - 60), 'Mesa, ahora', font=small, fill=(0xC9, 0xB3, 0x91))
        sheet.paste(old, (x, y0), old)
        d.text((x, y0 + 520), 'Mesa, propuesta', font=small, fill=(0xE8, 0xB8, 0x4A))
        sheet.paste(new, (x, y0 + 580), new)
        d.text((x + 380, y0 - 60), 'Duelo y explorador, propuesta', font=small, fill=(0xE8, 0xB8, 0x4A))
        sheet.paste(face, (x + 360, y0 - 20), face)
        x += 1180
    # Leyenda: color del borde y del rótulo de cada categoría (las 10 balas usan estas 8).
    d.text((60, 1300), 'Color por categoría', font=small, fill=(0xC9, 0xB3, 0x91))
    chip = font('BarlowCondensed-Bold.ttf', 26)
    cx = 60
    for key in ('normal', 'pierce', 'global', 'state', 'heal', 'miss', 'draw', 'discard'):
        label, edge, accent = CAT[key]
        w = int(d.textlength(label, font=chip)) + 44
        d.rounded_rectangle((cx, 1360, cx + w, 1420), 14, fill=(0x1B, 0x0D, 0x09), outline=edge, width=5)
        d.text((cx + 22, 1373), label, font=chip, fill=accent)
        cx += w + 18
    os.makedirs(SHOTS, exist_ok=True)
    path = os.path.join(SHOTS, 'BulletStyle_proposal.png')
    sheet.save(path)
    print(path)


def main():
    if '--preview' in sys.argv:
        preview()
        return
    os.makedirs(OUT, exist_ok=True)
    for i in range(len(BULLETS)):
        # T_Bullet_XX: misma proporción que el arte antiguo (280 x 400), al doble; lo usan M_Bullet_XX (carta 3D) y la elección de bala.
        table_card(i).resize((560, 800), Image.LANCZOS).save(os.path.join(OUT, 'T_Bullet_%02d.png' % i))
        big_face(i).save(os.path.join(OUT, 'T_BulletFace_%02d.png' % i))
    print('HOC_BULLET_ART_DONE')


if __name__ == '__main__':
    main()
