# Rediseño v1 (verificación): retratos grises para jugadores eliminados (tu lugar, impacto y orden de caída).
# Lee SourceArt/Redesign/UI/T_Portrait_<key>.png y escribe T_Portrait_<key>_Gray.png (luminancia, alfa intacto).
# Scripts/apply_gray_portraits.py los importa a /Game/HookOrCrook/Textures/Redesign/UI.
import os
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UI = os.path.join(ROOT, 'SourceArt', 'Redesign', 'UI')
for key in ('gatlia', 'lecler', 'outlaw', 'tmat8', 'veyra'):
    im = Image.open(os.path.join(UI, f'T_Portrait_{key}.png')).convert('RGBA')
    gray = im.convert('L').point(lambda v: int(v * .78 + 20))  # algo más plano para leerse como "fuera"
    out = Image.merge('RGBA', (gray, gray, gray, im.getchannel('A')))
    out.save(os.path.join(UI, f'T_Portrait_{key}_Gray.png'))
print('HOC_GRAY_PORTRAITS_DONE')
