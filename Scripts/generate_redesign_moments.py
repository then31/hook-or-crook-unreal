# Rediseño v1, etapa 5: arte de los momentos de cámara (ventana de defensa e impacto de @#$%!).
# Se ejecuta fuera de Unreal (Python + Pillow). Escribe en SourceArt/Redesign/Moments;
# Scripts/apply_redesign_moments.py lo importa.
#   - T_BulletFace_XX: bala revelada grande (768 x 1056 de diseño) con arte a sangre, nombre y efecto abajo,
#     borde #2A1A0E, contorno #E0563F y brillo rojo horneado en un margen de 80.
#   - T_Impact_Art: arte de @#$%! a pantalla completa, oscurecido hacia los bordes.
#   - T_Defense_Bg: fondo de la ventana de defensa (radial rojo oscuro con dos franjas a −8°).
#   - T_FigureGlow_<personaje>: contorno desenfocado de cada figura (blanco con alfa), para teñirlo en Slate.
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = r'C:\WORK\Board Games\Hook or Crook\by my assets - new\new_images'
FONTS = os.path.join(ROOT, 'Content', 'HookOrCrook', 'Fonts')
OUT = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Moments')
RIVALS = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Scene', 'Rivals')

# Mismo orden que BulletCardInfo.h.
BULLETS = [
    ('Eat Lead!', 'Eat Lead!.jpg', 'El objetivo recibe 1 daño normal.'),
    ('To the Bone!', 'To the Bone!.jpg', 'El objetivo recibe 1 daño perforante. No se puede bloquear.'),
    ('@#$%!', '@#$%!.jpg', 'Todos reciben 1 daño inevitable, salvo los congelados.'),
    ('Bite the Dust!', 'Bite the Dust!.jpg', '1 daño normal. Si lo recibe, ese jugador elige a otro para recibir 1 daño.'),
    ('Rattlesnake!', 'Rattlesnake!.jpg', '1 daño normal. Quien lo recibe queda envenenado.'),
    ('Freeze!', 'Freeze!.jpg', 'El objetivo queda congelado.'),
    ('Lucky Break!', 'Lucky Break!.jpg', 'El objetivo cura 1 herida.'),
    ('Miss!', 'Miss!.jpg', 'El disparo falla. Sin efecto.'),
    ('Reload!', 'Reload!.jpg', 'El objetivo roba 1 carta de acción.'),
    ('Shocker!', 'Shocker!.jpg', 'El objetivo descarta 1 carta de acción.'),
]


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


def bullet_face(index):
    name, art_file, effect = BULLETS[index]
    W, H, M, B, R = 768, 1056, 80, 12, 34
    card = cover(Image.open(os.path.join(ART, art_file)).convert('RGB'), (W - 2 * B, H - 2 * B), 0.3).convert('RGBA')
    # Franja inferior: transparente → #0D0604 al 96 %, con nombre (Pirata One de 96) y efecto (Barlow 600 de 43).
    d = ImageDraw.Draw(card)
    fname, feff = font('PirataOne-Regular.ttf', 96), font('BarlowCondensed-SemiBold.ttf', 43)
    lines = wrap(d, effect, feff, card.width - 86)
    text_h = 96 + 14 + len(lines) * 52 + 38
    strip_h = text_h + 96
    ramp = (np.minimum(1.0, np.arange(strip_h) / (strip_h * 0.45)) * 0.96 * 255).astype(np.uint8)
    strip = Image.new('RGBA', (card.width, strip_h), (0x0D, 0x06, 0x04, 0))
    strip.putalpha(Image.fromarray(np.repeat(ramp[:, None], card.width, 1), 'L'))
    card.alpha_composite(strip, (0, card.height - strip_h))
    y = card.height - text_h
    d.text((43, y - 12), name, font=fname, fill=(0xFF, 0xF4, 0xDE))
    y += 96 + 14
    for line in lines:
        d.text((43, y), line, font=feff, fill=(0xF3, 0xD9, 0xB8))
        y += 52
    out = Image.new('RGBA', (W + 2 * M, H + 2 * M), (0, 0, 0, 0))
    # Brillo rojo #FF3B2E y contorno #E0563F.
    glow = Image.new('L', out.size, 0)
    ImageDraw.Draw(glow).rounded_rectangle((M - 8, M - 8, M + W + 8, M + H + 8), R + 8, fill=255)
    glow = glow.filter(ImageFilter.GaussianBlur(44))
    red = Image.new('RGBA', out.size, (0xFF, 0x3B, 0x2E, 0))
    red.putalpha(glow.point(lambda v: int(v * 0.8)))
    out.alpha_composite(red)
    edge = Image.new('RGBA', (W + 14, H + 14), (0xE0, 0x56, 0x3F, 255))
    out.paste(edge, (M - 7, M - 7), rounded_mask(edge.size, R + 7))
    frame = Image.new('RGBA', (W, H), (0x2A, 0x1A, 0x0E, 255))
    out.paste(frame, (M, M), rounded_mask((W, H), R))
    out.paste(card, (M + B, M + B), rounded_mask(card.size, R - B))
    return out


def impact_art():
    W, H = 1920, 1080
    art = cover(Image.open(os.path.join(ART, '@#$%!.jpg')).convert('RGB'), (W, H), 0.35)
    base = Image.blend(Image.new('RGB', (W, H), (0x1A, 0x06, 0x04)), art, 0.75)
    # Radial: centro #FF8A3A al 20 %, bordes #1A0604 al 93 %.
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    t = np.clip(np.sqrt(((xx - W * 0.5) / (W * 0.6)) ** 2 + ((yy - H * 0.45) / (H * 0.55)) ** 2) / 0.8, 0, 1)[..., None]
    c0, c1 = np.array([0xFF, 0x8A, 0x3A], np.float32), np.array([0x1A, 0x06, 0x04], np.float32)
    color = c0 + (c1 - c0) * t
    alpha = 0.2 + (0.93 - 0.2) * t
    out = np.asarray(base, np.float32) * (1 - alpha) + color * alpha
    return Image.fromarray(np.clip(out + .5, 0, 255).astype(np.uint8), 'RGB')


def defense_background():
    # Radial (70 % x 70 % centrado en 50 % / 40 %): #4A1210 → #1F0907 al 60 % → #0A0404,
    # cruzado por dos franjas rojas a −8° (coordenadas del concepto de 1600 x 900, escala 1,2).
    W, H, S = 1920, 1080, 1.2
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    t = np.clip(np.sqrt(((xx - W * 0.5) / (W * 0.7)) ** 2 + ((yy - H * 0.4) / (H * 0.7)) ** 2), 0, 1)[..., None]
    c0, c1, c2 = (np.array(c, np.float32) for c in ((0x4A, 0x12, 0x10), (0x1F, 0x09, 0x07), (0x0A, 0x04, 0x04)))
    color = np.where(t < 0.6, c0 + (c1 - c0) * (t / 0.6), c1 + (c2 - c1) * ((t - 0.6) / 0.4))
    img = Image.fromarray(np.clip(color + .5, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    for top, height, rgb, alpha in ((250, 180, (0x8E, 0x1D, 0x14), 0.55), (300, 40, (0xD8, 0x40, 0x2A), 0.6)):
        band = Image.new('RGBA', (int(2000 * S), int(height * S)), rgb + (int(alpha * 255),))
        band = band.rotate(8, resample=Image.BICUBIC, expand=True)
        cx, cy = (-200 + 1000) * S, (top + height * 0.5) * S
        img.alpha_composite(band, (int(cx - band.width / 2), int(cy - band.height / 2)))
    return img.convert('RGB')


def figure_glow(key):
    src = Image.open(os.path.join(RIVALS, 'T_Rival_%s.png' % key)).convert('RGBA')
    small = src.resize((src.width // 2, src.height // 2), Image.LANCZOS)
    a = small.getchannel('A').point(lambda v: 255 if v > 200 else 0).filter(ImageFilter.GaussianBlur(18))
    out = Image.new('RGBA', small.size, (255, 255, 255, 0))
    out.putalpha(a)
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    # Desde el 15/12/2026 las caras de bala (T_BulletFace_XX) las genera Scripts/generate_redesign_bullets.py.
    impact_art().save(os.path.join(OUT, 'T_Impact_Art.png'))
    defense_background().save(os.path.join(OUT, 'T_Defense_Bg.png'))
    for key in ('gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra'):
        figure_glow(key).save(os.path.join(OUT, 'T_FigureGlow_%s.png' % key))
    print('HOC_MOMENTS_ART_DONE')


if __name__ == '__main__':
    main()
