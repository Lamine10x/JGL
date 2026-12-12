# Icone + banniere animee :  make_assets.py icone.jpg dossier_des_images_de_la_video
import glob, os, struct, sys
from array import array
from PIL import Image, ImageDraw
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
A = os.path.join(R, "assets"); os.makedirs(A, exist_ok=True)

# --- icone : le carre bleu, coins arrondis remplis du bleu du bord
src = Image.open(sys.argv[1]).convert("RGB").crop((229, 209, 1051, 1031))
S = src.size[0]; m = Image.new("L", (S, S), 0); ImageDraw.Draw(m).rounded_rectangle((3, 3, S - 4, S - 4), 132, fill=255)
ic = Image.composite(src, Image.new("RGB", (S, S), (30, 48, 68)), m)
ic.save(os.path.join(A, "icone.png")); ic.resize((48, 48), Image.LANCZOS).save(os.path.join(R, "icon.png"))
ic.crop((215, 50, 665, 500)).resize((20, 20), Image.LANCZOS).save(os.path.join(R, "romfs", "logo.png"))

# --- banniere : 400x240, format framebuffer 3DS, differences entre images
W, H = 400, 240
def load(p):
    im = Image.open(p).convert("RGB").resize((W, 225), Image.LANCZOS); o = Image.new("RGB", (W, H))
    o.paste(im.crop((0, 0, W, 1)).resize((W, 7)), (0, 0)); o.paste(im, (0, 7)); o.paste(im.crop((0, 224, W, 225)).resize((W, 8)), (0, 232))
    return o.transpose(Image.Transpose.ROTATE_270).tobytes()  # lignes de 240 pixels, de bas en haut
fs = [load(p) for p in sorted(glob.glob(os.path.join(sys.argv[2], "*.png")))]
c565 = lambda f, i: (f[i*3] & 0xf8) << 8 | (f[i*3+1] & 0xfc) << 3 | f[i*3+2] >> 3
cur = bytearray(fs[0]); out = struct.pack("<I", len(fs)) + array("H", [c565(fs[0], i) for i in range(W * H)]).tobytes()
for f in fs[1:] + fs[:1]:
    ch = [i for i in range(W * H) if max(abs(f[i*3+k] - cur[i*3+k]) for k in (0, 1, 2)) > 12]
    ops = array("H"); pos = k = 0
    while k < len(ch):
        j = k
        while j + 1 < len(ch) and ch[j + 1] - ch[j] <= 2 and ch[j] - ch[k] < 60000: j += 1
        a, b = ch[k], ch[j] + 1
        skip = a - pos
        while skip > 65535: ops.extend([65535, 0]); skip -= 65535
        ops.extend([skip, b - a]); ops.extend(c565(f, i) for i in range(a, b)); cur[a*3:b*3] = f[a*3:b*3]; pos = b; k = j + 1
    out += struct.pack("<I", len(ops)) + ops.tobytes()
open(os.path.join(R, "romfs", "banner.bin"), "wb").write(out)
Image.open(sorted(glob.glob(os.path.join(sys.argv[2], "*.png")))[0]).convert("RGB").save(os.path.join(A, "banniere.png"))
print("banniere :", len(fs), "images,", len(out) // 1024, "Ko")
