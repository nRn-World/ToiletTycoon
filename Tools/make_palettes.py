"""Makes recolored copies of the Mini Characters colormap so every visitor can get different hair, clothes, shoes and skin."""
import colorsys, os, random
from PIL import Image

SRC = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty/chars_mini/Models/FBX format/Textures/colormap.png"
OUT = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty/palettes"
os.makedirs(OUT, exist_ok=True)

SKIN = [(253, 228, 199), (242, 191, 153), (241, 151, 108), (246, 209, 165), (248, 215, 175), (248, 212, 170)]
SKIN_TONES = [(253, 228, 199), (242, 191, 153), (232, 168, 124), (198, 134, 96), (141, 85, 54), (98, 58, 38)]

def near(c, ref, tol=14):
    return all(abs(a - b) <= tol for a, b in zip(c, ref))

NATURAL = [(35, 28, 26), (62, 42, 30), (92, 58, 36), (140, 98, 56), (196, 154, 84), (222, 190, 120), (150, 70, 40),
           (170, 170, 172), (60, 70, 100), (45, 60, 80), (84, 100, 84), (120, 60, 70), (80, 80, 84), (210, 210, 205), (58, 90, 120)]

def shift(c, h, s, v, rnd=None):
    r, g, b = [x / 255 for x in c]
    hh, ss, vv = colorsys.rgb_to_hsv(r, g, b)
    if ss < 0.25 and vv > 0.12:           # greys / near-blacks -> natural hair, trousers and shoe tones
        base = NATURAL[int(h * 997) % len(NATURAL)]
        k = 0.75 + 0.5 * vv
        return tuple(min(255, int(x * k)) for x in base)
    hh = (hh + h) % 1.0
    ss = min(0.62, max(0.22, ss * (0.45 + 0.3 * s)))   # calmer, never neon
    vv = min(0.9, max(0.38, vv * (0.75 + 0.25 * v)))
    return tuple(int(round(x * 255)) for x in colorsys.hsv_to_rgb(hh, ss, vv))

base = Image.open(SRC).convert("RGBA")
px = base.load()
w, h = base.size
colors = {px[x, y][:3] for x in range(w) for y in range(h)}

for k in range(24):
    rnd = random.Random(1000 + k)
    skin = SKIN_TONES[k % len(SKIN_TONES)]
    hue_for = {}
    img = base.copy(); ip = img.load()
    for x in range(w):
        for y in range(h):
            r, g, b, a = px[x, y]
            c = (r, g, b)
            if c == (0, 0, 0):
                continue
            if any(near(c, s) for s in SKIN):
                # keep the shading difference from the base skin tone
                f = sum(c) / (sum(SKIN[0]) or 1)
                ip[x, y] = tuple(min(255, int(v * f)) for v in skin) + (a,)
                continue
            key = (r // 24, g // 24, b // 24)
            if key not in hue_for:
                hue_for[key] = (rnd.random(), rnd.uniform(0.6, 1.25), rnd.uniform(0.7, 1.2))
            hh, ss, vv = hue_for[key]
            ip[x, y] = shift(c, hh, ss, vv) + (a,)
    img.save(os.path.join(OUT, f"pal_{k:02d}.png"))
print("palettes", len(os.listdir(OUT)))
