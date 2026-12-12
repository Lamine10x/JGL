# Genere source/font_data.h a partir de DejaVu Sans (livree avec matplotlib, licence libre)
import os, matplotlib
from PIL import Image, ImageDraw, ImageFont
fd = os.path.join(matplotlib.get_data_path(), "fonts", "ttf"); R, B = os.path.join(fd, "DejaVuSans.ttf"), os.path.join(fd, "DejaVuSans-Bold.ttf")
chars = list(range(32, 127)) + list(range(160, 256)) + list(range(0x400, 0x460)) + [0x152, 0x153, 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2026, 0x20ac]
out = ["// genere par tools/genfont.py", "typedef struct { u16 ch; u8 adv, w, h; s8 x, y; u16 off; } Glyph;",
       "static const u16 NGLYPH = %d;" % len(chars)]
hs, bs = [], []
for n, (ttf, size) in enumerate(((R, 10), (R, 12), (R, 16), (B, 12), (B, 16))):
    f = ImageFont.truetype(ttf, size); asc, desc = f.getmetrics(); hs.append(asc + desc); bs.append(asc)
    data, gl = [], []
    for c in chars:
        s = chr(c); l, t, r, b = f.getbbox(s); w, h = max(0, r - l), max(0, b - t)
        gl.append("{%d,%d,%d,%d,%d,%d,%d}" % (c, round(f.getlength(s)), w, h, l, t, len(data)))
        if w and h:
            im = Image.new("L", (w, h), 0); ImageDraw.Draw(im).text((-l, -t), s, font=f, fill=255); data += list(im.tobytes())
    out.append("static const Glyph glyphs%d[] = {%s};" % (n, ",".join(gl)))
    assert len(data) < 65536
    out.append("static const u8 bits%d[] = {%s};" % (n, ",".join(map(str, data))))
out.append("static const u8 fontH[] = {%s}, fontB[] = {%s};" % (",".join(map(str, hs)), ",".join(map(str, bs))))
open(os.path.join(os.path.dirname(__file__), "..", "source", "font_data.h"), "w").write("\n".join(out) + "\n")
print(hs, bs)
