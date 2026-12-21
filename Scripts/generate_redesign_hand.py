# Rediseño v1, etapa 4: arte de la mano, tu retrato y el botón principal.
# Se ejecuta fuera de Unreal (Python + Pillow). Escribe en SourceArt/Redesign/Hand y SourceArt/Redesign/UI;
# Scripts/apply_redesign_hand.py lo importa.
#   - Cartas de acción: 360 x 509 de diseño (dibujadas al doble y guardadas a 512 x 1024 para tener mipmaps).
#     Arte a sangre completa, borde de 10 con el color del tipo, radio 24, franja oscura arriba con nombre y tipo.
#     Tres variantes: normal, jugable (borde latón #FFCF6A con brillo) y apagada (gris al 85 %, brillo al 45 %).
#   - Retrato circular de cada personaje (busto) y el botón principal en sus tres estados.
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops, ImageOps

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = r'C:\WORK\Board Games\Hook or Crook\by my assets - new\new_images'
FONTS = os.path.join(ROOT, 'Content', 'HookOrCrook', 'Fonts')
OUT_HAND = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Hand')
OUT_UI = os.path.join(ROOT, 'SourceArt', 'Redesign', 'UI')
CHARS = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Characters')
ICONS = os.path.join(ROOT, 'SourceArt', 'Redesign', 'Icons', '512')
# Iconos en la línea del tipo (pedido del usuario, 18/12/2026): el del tipo delante del rótulo y, en las cartas
# que defienden de una bala, cómo lo hacen (bloquear, esquivar o redirigir) al final.
TYPE_ICON = {'A': 'Type_Attack', 'D': 'Type_Defense', 'Q': 'Type_Quick', 'AD': 'Type_AttackDefense'}
DEFENSE_ICON = {'Overcharge': 'Def_Evade', 'Steel Shield Marshal': 'Def_Block', 'Switcheroo': 'Def_Redirect',
                'Return to Sender': 'Def_Redirect'}

# Mismo orden que ActionCardInfo.h (tipo = Id / 4).
CARDS = [
    ('Bullseyes', 'Bullseyes.jpg', 'A'),
    ('Doc\u2019s Remedy', 'Doc\u2019s Remedy.jpg', 'Q'),
    ('Guns Down', 'Guns Down.jpg', 'Q'),
    ('High Noon', 'High Noon.jpg', 'A'),
    ('Outlawed', 'OUTLAWED.jpg', 'Q'),
    ('Overcharge', 'Overcharge.jpg', 'D'),
    ('Peacemaker Peek', 'Peacemaker Peek.jpg', 'AD'),
    ('Purrfect Payback', 'card_purrfect_payback.jpg', 'D'),
    ('Quick Draw', 'Quick Draw.jpg', 'A'),
    ('Return to Sender', 'Return to Sender.jpg', 'AD'),
    ('Ruthless Negotiation', 'Ruthless Negotiation.jpg', 'AD'),
    ('Second Wind', 'Second Wind.jpg', 'AD'),
    ('Sleight of Hand', 'Sleight of Hand.jpg', 'Q'),
    ('Snakebite', 'Snakebite.jpg', 'A'),
    ('Steel Shield Marshal', 'card_Steel Shield Marshal.jpg', 'D'),
    ('Switcheroo', 'Switcheroo.jpg', 'D'),
    ('Trick Shot', 'Trick-Shot.jpg', 'AD'),
]
EDGE = {'A': (0xA8, 0x32, 0x1F), 'D': (0x2F, 0x6D, 0x78), 'Q': (0x8A, 0x6A, 0x2A)}
TEXT = {'A': (0xE0, 0x56, 0x3F), 'D': (0x4F, 0xB8, 0xC9), 'Q': (0xE8, 0xB8, 0x4A)}
LABEL = {'A': 'ATAQUE', 'D': 'DEFENSA', 'Q': 'RÁPIDA'}
BRASS = (0xFF, 0xCF, 0x6A)

S = 2  # escala de dibujo: 1 unidad de diseño = 2 px
W, H = 360 * S, 509 * S
BORDER, RADIUS = 10 * S, 24 * S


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


def spaced(draw, xy, text, fnt, fill, spacing):
    x, y = xy
    for ch in text:
        draw.text((x, y), ch, font=fnt, fill=fill)
        x += draw.textlength(ch, font=fnt) + spacing
    return x


def spaced_width(draw, text, fnt, spacing):
    return sum(draw.textlength(ch, font=fnt) for ch in text) + spacing * max(0, len(text) - 1)


def icon(name, px, color):
    """Icono de SourceArt/Redesign/Icons (silueta blanca) recortado a su contenido, de px de alto y teñido."""
    img = Image.open(os.path.join(ICONS, 'T_Icon_%s.png' % name)).convert('RGBA')
    a = img.getchannel('A')
    a = a.crop(a.getbbox())
    a = a.resize((max(1, int(round(a.width * px / a.height))), int(px)), Image.LANCZOS)
    out = Image.new('RGBA', a.size, color + (0,))
    out.putalpha(a)
    return out


def edge_fill(kind, size):
    """Relleno del borde: un color por tipo; las cartas de ataque y defensa van de rojo a turquesa."""
    if kind != 'AD':
        return Image.new('RGB', size, EDGE[kind])
    a, b = EDGE['A'], EDGE['D']
    grad = Image.new('RGB', size)
    px = grad.load()
    for yy in range(size[1]):
        for xx in range(0, size[0]):
            t = min(1.0, max(0.0, (xx / size[0] * 0.6 + yy / size[1] * 0.4 - 0.25) / 0.5))
            px[xx, yy] = tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))
    return grad


def card(index, variant):
    name, art_file, kind = CARDS[index]
    outer = rounded_mask((W, H), RADIUS)
    inner_box = (BORDER, BORDER, W - BORDER, H - BORDER)
    inner_size = (inner_box[2] - inner_box[0], inner_box[3] - inner_box[1])
    inner = rounded_mask(inner_size, RADIUS - BORDER)

    art = Image.open(os.path.join(ART, art_file)).convert('RGB')
    art = cover(art, inner_size, 0.35)

    # Franja superior: #0D0604 al 95 % hasta el 60 % de su alto, luego a transparente.
    canvas = art.convert('RGBA')
    d = ImageDraw.Draw(canvas)
    pad = 8 * 2.4 * S
    name_px = 48 * S
    fname = font('PirataOne-Regular.ttf', name_px)
    max_w = inner_size[0] - 2 * pad
    lines = [name]
    while d.textlength(name, font=fname) > max_w and name_px > 38 * S:
        name_px -= 1
        fname = font('PirataOne-Regular.ttf', name_px)
    if d.textlength(name, font=fname) > max_w:
        words = name.split()
        lines = [' '.join(words[:len(words) // 2]), ' '.join(words[len(words) // 2:])]
    type_px = 31 * S
    ftype = font('BarlowCondensed-Bold.ttf', type_px)
    line_h = name_px * 1.0
    strip_h = int(pad + line_h * len(lines) + 4 * 2.4 * S + type_px * 1.1 + 24 * 2.4 * S)
    solid = int(strip_h * 0.6)
    strip = Image.new('RGBA', (inner_size[0], strip_h), (0x0D, 0x06, 0x04, 0))
    sp = strip.load()
    for yy in range(strip_h):
        a = 0.95 if yy < solid else 0.95 * (1 - (yy - solid) / max(1, strip_h - solid)) ** 1.4
        for xx in range(inner_size[0]):
            sp[xx, yy] = (0x0D, 0x06, 0x04, int(a * 255))
    canvas.alpha_composite(strip)
    y = pad - name_px * 0.12
    for line in lines:
        d.text((pad, y), line, font=fname, fill=(0xFF, 0xF4, 0xDE))
        y += line_h
    y += 4 * 2.4 * S
    tracking = 1.5 * 2.4 * S
    # Iconos a la altura de las mayúsculas del rótulo (Barlow Condensed: de 0,22 a 0,92 del cuerpo, más o menos).
    icon_px = type_px * 0.95
    icon_y = int(y + type_px * 0.57 - icon_px / 2)
    cream = (0xE8, 0xD6, 0xB8)
    ti = icon(TYPE_ICON[kind], icon_px, cream if kind == 'AD' else TEXT[kind])
    canvas.alpha_composite(ti, (int(pad), icon_y))
    x0 = pad + ti.width + 10 * S
    if kind == 'AD':
        x = spaced(d, (x0, y), 'ATAQUE', ftype, TEXT['A'], tracking)
        x = spaced(d, (x + tracking, y), '·', ftype, cream, tracking)
        x = spaced(d, (x + tracking, y), 'DEFENSA', ftype, TEXT['D'], tracking)
    else:
        x = spaced(d, (x0, y), LABEL[kind], ftype, TEXT[kind], tracking)
    if name in DEFENSE_ICON:
        di = icon(DEFENSE_ICON[name], icon_px, TEXT['D'])
        canvas.alpha_composite(di, (int(x + 12 * S), icon_y))

    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    border = edge_fill(kind, (W, H)).convert('RGBA')
    if variant == 'play':
        border = Image.new('RGBA', (W, H), BRASS + (255,))
    out.paste(border, (0, 0), outer)
    out.paste(canvas, inner_box[:2], inner)
    if variant == 'play':
        # Brillo latón hacia adentro desde el borde.
        glow = Image.new('L', inner_size, 0)
        ImageDraw.Draw(glow).rounded_rectangle((0, 0, inner_size[0] - 1, inner_size[1] - 1), RADIUS - BORDER, outline=255, width=16 * S)
        glow = glow.filter(ImageFilter.GaussianBlur(14 * S))
        glow = ImageChops.multiply(glow, inner)
        layer = Image.new('RGBA', inner_size, BRASS + (0,))
        layer.putalpha(glow.point(lambda v: int(v * 0.75)))
        out.alpha_composite(layer, inner_box[:2])
    if variant == 'dim':
        rgb = out.convert('RGB')
        gray = ImageOps.grayscale(rgb).convert('RGB')
        rgb = Image.blend(rgb, gray, 0.85).point(lambda v: int(v * 0.45))
        rgb.putalpha(out.getchannel('A'))
        out = rgb
    out.putalpha(outer)
    return out


def portrait(key):
    """Busto dentro de un círculo de 452 (480 menos el borde de 14), fondo radial #6B2A18 → #2A0F0A."""
    size = 512
    bg = Image.new('RGB', (size, size))
    px = bg.load()
    for yy in range(size):
        for xx in range(size):
            dx, dy = (xx - size * 0.5) / size, (yy - size * 0.3) / size
            t = min(1.0, (dx * dx + dy * dy) ** 0.5 / 0.75)
            a, b = (0x6B, 0x2A, 0x18), (0x2A, 0x0F, 0x0A)
            px[xx, yy] = tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))
    bust = Image.open(os.path.join(CHARS, 'T_Char_%s_Bust.png' % key)).convert('RGBA')
    bust = cover(bust, (size, size), 0.10)
    img = bg.convert('RGBA')
    img.alpha_composite(bust)
    m = Image.new('L', (size * 4, size * 4), 0)
    ImageDraw.Draw(m).ellipse((0, 0, size * 4 - 1, size * 4 - 1), fill=255)
    img.putalpha(m.resize((size, size), Image.LANCZOS))
    return img


def button(top, bottom, shadow):
    """Botón principal 768 x 173 con sombra inferior de 14 (degradado vertical, radio 19)."""
    w, h, drop = 768, 173, 14
    out = Image.new('RGBA', (w, h + drop), (0, 0, 0, 0))
    out.paste(Image.new('RGBA', (w, h), shadow + (255,)), (0, drop), rounded_mask((w, h), 19))
    grad = Image.new('RGB', (w, h))
    gd = ImageDraw.Draw(grad)
    for yy in range(h):
        t = yy / (h - 1)
        gd.line((0, yy, w, yy), fill=tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3)))
    out.paste(grad.convert('RGBA'), (0, 0), rounded_mask((w, h), 19))
    return out


def main():
    os.makedirs(OUT_HAND, exist_ok=True)
    os.makedirs(OUT_UI, exist_ok=True)
    for i in range(len(CARDS)):
        for variant, suffix in (('normal', ''), ('play', '_Play'), ('dim', '_Dim')):
            card(i, variant).resize((512, 1024), Image.LANCZOS).save(os.path.join(OUT_HAND, 'T_Hand_%02d%s.png' % (i, suffix)))
    for key in ('gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra'):
        portrait(key).save(os.path.join(OUT_UI, 'T_Portrait_%s.png' % key))
    button((0xD8, 0x40, 0x2A), (0x8E, 0x1D, 0x14), (0x4A, 0x0D, 0x08)).save(os.path.join(OUT_UI, 'T_Button_Primary.png'))
    button((0xEC, 0x58, 0x3C), (0xA6, 0x26, 0x1A), (0x4A, 0x0D, 0x08)).save(os.path.join(OUT_UI, 'T_Button_PrimaryHover.png'))
    button((0x3A, 0x22, 0x18), (0x24, 0x13, 0x0D), (0x12, 0x08, 0x06)).save(os.path.join(OUT_UI, 'T_Button_PrimaryOff.png'))
    print('HOC_HAND_ART_DONE')


if __name__ == '__main__':
    main()
