# Recorta una captura QA de la ventana PIE al área 16:9 de la mesa (sin marco ni bandas negras) y la deja a 1280 px.
# Uso: python Scripts/crop_qa_capture.py <png> [<png> ...]
import sys
from PIL import Image

for path in sys.argv[1:]:
    im = Image.open(path)
    w, h = im.size
    if w > 1400:  # captura cruda de la ventana: quita marco y título
        im = im.crop((2, 37, w - 2, h - 2))
        w, h = im.size
    cw, ch = (round(h * 16 / 9), h) if w / h > 16 / 9 else (w, round(w * 9 / 16))
    x, y = (w - cw) // 2, (h - ch) // 2
    im = im.crop((x, y, x + cw, y + ch)).resize((1280, 720), Image.LANCZOS)
    im.save(path)
    print(path, im.size)
