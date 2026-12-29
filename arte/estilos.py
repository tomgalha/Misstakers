# Una sola escena vectorial, seis maneras de dibujarla. python3 estilos.py [estilo ...]
import sys, math, random, warnings
warnings.filterwarnings('ignore')
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter as gf, map_coordinates
from shapely.geometry import Polygon, LineString, Point, box, MultiPolygon
from shapely.ops import unary_union, transform
from shapely import affinity as af

W, H, S = 760, 530, 2
TITULO = 'Misstakers'
import os
F = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'f', '')
rgb = lambda h: np.array([(h >> 16) & 255, (h >> 8) & 255, h & 255], float) / 255

# ------------------------------------------------------------------ geometria
def line(p, r): return LineString(p).buffer(r)
def taper(p, r0, r1):
    out = []
    for i in range(len(p) - 1):
        a, b = p[i], p[i + 1]; ra = r0 + (r1 - r0) * i / (len(p) - 1); rb = r0 + (r1 - r0) * (i + 1) / (len(p) - 1)
        out.append(unary_union([Point(a).buffer(ra), Point(b).buffer(rb)]).convex_hull)
    return unary_union(out)
def ell(x, y, rx, ry, a=0): return af.rotate(af.scale(Point(x, y).buffer(1, 24), rx, ry), a, origin=(x, y))
def arc(cx, cy, rx, ry, a0, a1, n=14): return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
def rbox(x0, y0, x1, y1, r): return box(x0 + r, y0 + r, x1 - r, y1 - r).buffer(r)
def leaf(x, y, r, a):
    p = [(-1, 0), (-.55, -.42), (.1, -.5), (.65, -.28), (1.05, 0), (.65, .28), (.1, .5), (-.55, .42)]
    g = Polygon(p).buffer(.16).union(LineString([(-1, 0), (-1.5, .1)]).buffer(.09)); return af.translate(af.rotate(af.scale(g, r, r, origin=(0, 0)), a, origin=(0, 0)), x, y)
def text_geom(s, font, px, cx, cy, spread=0):
    f = ImageFont.truetype(F + font + '.ttf', int(px * 6)); out = []; x = 0
    for ch in s:
        w = f.getlength(ch)
        if ch != ' ':
            im = Image.new('L', (int(w) + 200, int(px * 11)), 0); ImageDraw.Draw(im).text((100, 100), ch, font=f, fill=255)
            cs, hi = cv2.findContours((np.array(im) > 127).astype('uint8'), cv2.RETR_CCOMP, cv2.CHAIN_APPROX_NONE); g = None
            polys = [(Polygon(c[:, 0, :]).buffer(0).simplify(.8), h[3]) for c, h in zip(cs, hi[0]) if len(c) > 8]
            for p, par in polys:
                if par < 0: g = p if g is None else g.union(p)
            for p, par in polys:
                if par >= 0: g = g.difference(p)
            out.append(af.translate(g, x - 100, -100))
        x += w + spread * 6
    u = unary_union(out).bounds; mx, my = (u[0] + u[2]) / 2, (u[1] + u[3]) / 2
    return [af.scale(af.translate(g, -mx, -my), 1 / 6, 1 / 6, origin=(0, 0)) for g in out], (cx, cy)

FX0, FY0, FX1, FY1 = 40, 80, 720, 366
FRAME = rbox(FX0, FY0, FX1, FY1, 14)
def terr(top, amp, fr, ph): return Polygon([(x, top + amp * math.sin(x * fr + ph) + amp * .5 * math.sin(x * fr * 2.3 + ph * 3)) for x in range(20, 745, 6)] + [(745, 400), (20, 400)]).intersection(FRAME)

def scene(title_font='fredoka', title_px=62, spread=1):
    """lista de (id, geometria, color, altura, tipo)"""
    R = random.Random(7); L = []; add = lambda i, g, c, h=1, k='obj': L.append((i, g, c, h, k))
    add('cielo', FRAME, 0x64788f, 1, 'soft')
    for t, a, f, p, c in ((122, 7, .012, 0, 0x8f8ca2), (156, 8, .010, 2, 0xc3979b), (196, 7, .013, 4, 0xe5ad8b), (232, 5, .011, 1, 0xf3cb93)): add('cielo', terr(t, a, f, p), c, 1, 'soft')
    add('lomas', terr(251, 5, .011, 1), 0x927a86, 1, 'land'); add('campo', terr(265, 3, .013, 4), 0xc99b57, 1, 'land')
    X = lambda i: 300 + i * 52 - i * i * 5; K = lambda i: 1 - i * .17; Y = lambda i: 278 - i * 3
    pp = [line([(X(i), Y(i)), (X(i), Y(i) - 40 * K(i))], 1.5 * K(i)) for i in range(4)] + [line([(X(i) - 6 * K(i), Y(i) - h * K(i)), (X(i) + 7 * K(i), Y(i) - h * K(i))], 1) for i in range(4) for h in (37, 30)]
    add('postes', unary_union(pp), 0x6b5148, .5, 'thin')
    ww = []
    for i in range(-1, 4):
        for h in (37, 30):
            a, b = (X(i) + 6 * K(i), Y(i) - h * K(i)), (X(i + 1) + 6 * K(i + 1), Y(i + 1) - h * K(i + 1)); ww.append(line([a, ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2 + 5 * K(i)), b], .55))
    add('cables', unary_union(ww), 0x5a4550, .3, 'thin'); add('pasto', terr(297, 4, .010, 2.4), 0x5f6a43, 1, 'land')
    # hamacas
    for x, dx, yb, tw in ((588, 0, 284, 0), (633, 13, 279, 3)):
        add('cadena', unary_union([line([(x - 9, 213), (x - 9 + dx, yb + tw)], .9), line([(x + 9, 213), (x + 9 + dx, yb - tw)], .9)]), 0xb9ada3, .5, 'thin'); add('asiento', line([(x - 11 + dx, yb + 1 + tw), (x + 11 + dx, yb + 1 - tw)], 3), 0x4d6a86, 1)
    add('hamaca', unary_union([line([(548, 212), (670, 210)], 3.6), line([(548, 212), (532, 322)], 3.4), line([(548, 212), (566, 306)], 3), line([(670, 210), (688, 322)], 3.4), line([(670, 210), (653, 306)], 3)]), 0xa8493a, 1.5)
    # farol
    add('farol', unary_union([taper([(196, 326), (196, 214)], 3.6, 2.8), line([(196, 214), (204, 201), (218, 199)], 2.6), ell(225, 203, 12, 5.5), ell(196, 326, 8, 5)]), 0x3f3a40, 1.5); add('luz', ell(225, 210, 7, 5), 0xffe2a0, .5, 'glow')
    # arbol
    rama = [(84, 184), (150, 174), (240, 177), (330, 175), (420, 168), (500, 163), (538, 156)]
    add('arbol', unary_union([taper([(84, 340), (88, 250), (80, 160), (66, 100)], 20, 6), taper([(84, 190), (124, 118)], 8, 4), taper([(84, 338), (56, 346)], 10, 4), taper([(88, 338), (118, 344)], 10, 4), taper(rama, 9.5, 3), taper([(152, 175), (172, 194)], 4.6, 2), taper([(436, 167), (462, 190)], 4, 2), taper([(490, 163), (512, 138)], 3.4, 1.6)]), 0x5f473c, 2)
    hj = (0xc9572f, 0xdd8a2e, 0xe3ae3f, 0xa83f2c, 0xd2702c, 0x8f8a3f); H_ = lambda x, y, r, h=1.2: add('hoja', leaf(x, y, r, R.random() * 360), R.choice(hj), h, 'leaf')
    for i in range(190):
        d = R.random() > .6; a = R.random() * 6.283; q = math.sqrt(R.random()); x = (134 if d else 78) + math.cos(a) * q * (60 if d else 52); y = (110 if d else 120) + math.sin(a) * q * (31 if d else 44)
        if y > 74 and x > 24: H_(x, y, 8 + 3.5 * R.random())
    for cx, cy, n in ((512, 140, 7), (463, 192, 4), (173, 197, 4)):
        for i in range(n): H_(cx + R.uniform(-11, 11), cy + R.uniform(-9, 9), 6.5)
    for i in range(46):
        x, y = 54 + R.random() ** 2 * 640, 310 + 46 * R.random()
        if not (205 < x < 440 and y > 312): H_(x, y, 4.6 + 2 * R.random(), .7)
    for x, y in ((240, 246), (150, 246), (430, 226), (520, 205), (286, 288)): H_(x, y, 6, 1.6)
    for i in range(44):
        x, y = 50 + R.random() * 660, 316 + R.random() * 42
        if not 205 < x < 520: add('pastito', unary_union([line([(x, y), (x - 3, y - 8)], .8), line([(x + 2, y), (x + 4, y - 7)], .8)]), 0x8a9458, .3, 'thin')
    # ampli
    add('manija', LineString([(460, 283), (464, 273), (484, 273), (488, 283)]).buffer(2.8), 0x3d3432, 1); add('ampli', rbox(438, 281, 510, 343, 7), 0x8a4a35, 2.2); add('rejilla', rbox(446, 300, 502, 338, 3), 0xeadfcf, .6)
    add('rayas', unary_union([line([(450 + i * 6, 304), (450 + i * 6, 334)], .8) for i in range(9)]), 0xc9b48f, .2, 'thin')
    for x, c in ((452, 0xd9a441), (463, 0xeadfcf), (474, 0x7391a8), (497, 0xff7a4a)): add('botoncito', ell(x, 291, 3, 3), c, .5, 'tiny')
    # nube y gotas
    for i in range(12):
        t = (i * .37 + .2) % 1; x, y = 557 + (i % 9) * 16.5, 146 + t * 152; add('gota', Polygon([(x, y - 9)] + arc(x, y, 4.6, 4.8, -25, 205)).buffer(.6), 0x7391a8, .8, 'tiny')
    add('nube', unary_union([ell(628, 140, 55, 22), ell(598, 130, 27, 24), ell(631, 116, 30, 27), ell(660, 130, 26, 22)]).buffer(4).buffer(-4), 0x9db5c9, 3)
    for x in (607, 653): add('cachete', ell(x, 137, 5, 3.4), 0xd9a093, .2, 'tiny')
    add('cara', unary_union([line(arc(616, 130, 5, 4.5, 200, 340), 1.4), line(arc(644, 130, 5, 4.5, 200, 340), 1.4), line(arc(630, 136, 4, 3.6, 20, 160), 1.3)]), 0x3d3432, .2, 'tiny')
    # pajaro en el nido
    add('pajaro', unary_union([ell(297, 150, 21, 16, 14), ell(312, 134, 12.5, 12), Polygon([(262, 143), (284, 142), (284, 158), (264, 152)]).buffer(2)]).buffer(3).buffer(-3), 0x6d92b0, 2); add('panza', ell(307, 154, 11, 9, 20), 0xeadfcf, .4)
    add('ala', ell(289, 146, 14, 7.5, -24), 0x4f728e, .8); add('pico', unary_union([Polygon([(322, 128), (334, 121), (324, 133)]), Polygon([(323, 134), (333, 137), (321, 138)])]).buffer(.8), 0xe09a35, .8, 'tiny'); add('ojo', line(arc(315, 133, 3.8, 3.2, 200, 340), 1.3), 0x3d3432, .2, 'tiny')
    cs = (0xa98457, 0x8c6a48, 0xc2a06c)
    for i in range(6):
        for s in (-1, 1): hw = 34 - i * 3.2; y = 148 + i * 4.3; add('nido', line([(300 - s * hw, y - 3 + R.uniform(-1.5, 1.5)), (300, y + 2.5), (300 + s * hw * .5, y + R.uniform(-2, 2))], 2.4), cs[(i * 2 + (s > 0)) % 3], .8, 'nido')
    # titulo
    g, (cx, cy) = text_geom(TITULO, title_font, title_px, 380, 40, spread); tc = (0xb9573f, 0xd9a441, 0x7391a8, 0x7d8a55, 0x7a5a45)
    for i, q in enumerate(g): add('titulo', af.translate(q, cx, cy + 1.6 * math.sin(i * 2.3)), tc[i % 5], 2, 'title')
    # controles
    for x, c, v in ((74, 0xd9a441, .5), (176, 0xb9573f, .25), (278, 0x7d8a55, .4), (380, 0x7391a8, .6), (482, 0x8f7596, .5), (688, 0xa39a94, .667)):
        add('perilla', ell(x, 432, 37, 37), c, 3, 'knob'); add('surco', ell(x, 432, 24, 24).difference(ell(x, 432, 21.7, 21.7)), c, .2, 'groove'); a = math.radians(-135 + 270 * v); add('bolita', ell(x + 23 * math.sin(a), 432 - 23 * math.cos(a), 7.5, 7.5), 0xf4ecdc, 1.6, 'ball')
    for i, c in enumerate((0xe3b341, 0xeadfcf)): add('boton', rbox(543 + i * 46, 407, 581 + i * 46, 453, 6), c, 1 if i == 0 else 2.6, 'button'); add('led', ell(562 + i * 46, 399, 4, 4), 0xff6a3a if i == 0 else 0x8a5a50, .6, 'tiny')
    return L
LAB = [(74, 'Compresor', 'empareja y da brillo'), (176, 'Distorsión', 'de limpio a roto'), (278, '2ª guitarra', 'duplica en stereo'), (380, 'Reverb + eco', 'de cerca a lejos'), (482, 'Cinta', 'cassette gastado'), (585, 'Chorus Juno', 'lento y ancho'), (688, 'Volumen', 'salida')]

# ------------------------------------------------------------------ utilidades
def polys(g): return [] if g.is_empty else [g] if g.geom_type == 'Polygon' else [p for p in g.geoms if p.geom_type == 'Polygon']
def mask(g, s=S, aa=3, w=W, h=H):
    im = Image.new('L', (int(w * s * aa), int(h * s * aa)), 0); d = ImageDraw.Draw(im); k = s * aa
    for p in polys(g):
        d.polygon([(x * k, y * k) for x, y in p.exterior.coords], fill=255)
        for i in p.interiors: d.polygon([(x * k, y * k) for x, y in i.coords], fill=0)
    return np.asarray(im.resize((int(w * s), int(h * s)), Image.BOX) if aa > 1 else im, float) / 255
class Win: # trabaja solo en la ventana que ocupa cada forma
    def __init__(s, g, pad=24):
        x0, y0, x1, y1 = g.bounds; s.x0 = max(0, int(x0 * S) - pad); s.y0 = max(0, int(y0 * S) - pad); s.x1 = min(W * S, int(x1 * S) + pad); s.y1 = min(H * S, int(y1 * S) + pad); s.w, s.h = s.x1 - s.x0, s.y1 - s.y0
        s.sl = (slice(s.y0, s.y1), slice(s.x0, s.x1))
    def mask(s, g):
        a = 3; im = Image.new('L', (s.w * a, s.h * a), 0); d = ImageDraw.Draw(im); f = lambda c: [((x * S - s.x0) * a, (y * S - s.y0) * a) for x, y in c]
        for p in polys(g):
            d.polygon(f(p.exterior.coords), fill=255)
            for i in p.interiors: d.polygon(f(i.coords), fill=0)
        return np.asarray(im.resize((s.w, s.h), Image.BOX), float) / 255
rng = np.random.default_rng(3)
def noise(sig, seed=0, n=(H * S + 400, W * S + 400)):
    z = gf(np.random.default_rng(seed).normal(size=n), sig, mode='wrap'); return z / z.std()
def wob(g, amp, fr=.05, seed=0, step=4):
    r = random.Random(seed); a, b, c, d = [r.uniform(0, 6.3) for _ in range(4)]
    f = lambda x, y, z=None: (np.asarray(x) + amp * (np.sin(np.asarray(y) * fr + a) + .5 * np.sin(np.asarray(x) * fr * 2.7 + b)), np.asarray(y) + amp * (np.sin(np.asarray(x) * fr + c) + .5 * np.sin(np.asarray(y) * fr * 2.3 + d)))
    o = transform(f, g.segmentize(step)); return o if o.is_valid else o.buffer(0)
def over(im, sl, a, col): im[sl] = im[sl] * (1 - a[..., None]) + col * a[..., None]
def shift(m, dx, dy): return cv2.warpAffine(m, np.float32([[1, 0, dx], [0, 1, dy]]), (m.shape[1], m.shape[0]))
def texts(im, big, small, bpx, spx, ink, soft, on, tint=lambda a: a, note=None, sky=0x3f5a24, dark=None):
    k = Image.new('L', im.shape[1::-1]); layers = {}
    def t(s, x, y, px, col, f):
        L_ = Image.new('L', im.shape[1::-1], 0); ImageDraw.Draw(L_).text((x * S, y * S), s, font=ImageFont.truetype(F + f + '.ttf', round(px * S)), fill=255, anchor='mm'); a = tint(np.asarray(L_, float) / 255); im[:] = im * (1 - a[..., None]) + rgb(col) * a[..., None]
    for x, n, s in LAB: t(n, x, 490, bpx, on if 'Juno' in n else ink, big); t(s, x, 511, spx, soft, small)
    nt = note or big
    t('I', 562, 431, bpx * 1.05, 0x3d3432, nt); t('II', 608, 431, bpx * 1.05, 0x3d3432, nt); t('C', 340, 200, bpx * 1.9, sky, nt); t('¡ahí está!', 340, 228, bpx * .98, sky, big)
    for i, l in enumerate('FACGCE'): t(l, 231 + i * 32, 337, bpx * (1.45 if i == 4 else 1.1), 0xd3ea92 if i == 4 else 0xfbf0d8, nt)
    t('ampli', 474, 354, bpx * .8, 0xfbf0d8, big)
def save(im, n): Image.fromarray((np.clip(im, 0, 1) * 255 + .5).astype('uint8')).save(f'{n}.png', optimize=True); print(n, flush=True)
def glow(im, cx, cy, r, col, k):
    y, x = np.mgrid[0:H * S, 0:W * S]; d = np.hypot(x / S - cx, y / S - cy) / r; a = np.exp(-2.2 * d * d) * k * mask(FRAME); im[:] = 1 - (1 - im) * (1 - a[..., None] * rgb(col))

# ------------------------------------------------------------------ 1. papel recortado
def papel():
    fib = .55 * noise(.8, 1) + .45 * noise((.6, 5), 2) + .25 * noise(30, 3); im = np.ones((H * S, W * S, 3)) * (1 + .006 * fib[:H * S, :W * S, None])
    for n, (i, g, c, h, k) in enumerate(scene('fredoka', 62, 1)):
        if k == 'groove': c = 0;
        if k not in ('thin', 'tiny', 'groove', 'ball', 'leaf', 'glow') : g = wob(g, .5, .06, n).simplify(.9 if k not in ('title',) else .5) # tijeretazos
        if k in ('soft', 'land') and i != 'cielo' or i == 'cielo' and n: g = g.intersection(FRAME.buffer(-.2 * n))
        w = Win(g, 40); m = w.mask(g); oy, ox = rng.integers(0, 380, 2); tx = fib[w.y0 + oy:w.y1 + oy, w.x0 + ox:w.x1 + ox]
        if k == 'groove': over(im, w.sl, m * .22, rgb(0x2a1c18)); continue
        hh = {'thin': .5, 'leaf': 1.1}.get(k, h * .9 + .5) * S
        for off, bl, al in ((hh * .7, hh * .55, .34), (hh * 1.7, hh * 1.9, .20)):
            sh = gf(shift(m, off * .75, off), bl); lim = 1 if n and k not in ('title', 'knob', 'button', 'ball') and i not in ('hoja', 'led') else 1; over(im, w.sl, np.clip(sh * al, 0, 1) * lim, rgb(0x2b2030))
        col = np.clip(rgb(c) * 1.06 + .02, 0, 1); body = col * (1 + .045 * tx[..., None]); e = np.clip(m - shift(m, 1.3, 1.6), 0, 1); e2 = np.clip(m - shift(m, -1.3, -1.6), 0, 1); body = body + .30 * e[..., None] - .13 * e2[..., None]
        over(im, w.sl, m, np.clip(body, 0, 1))
    glow(im, 225, 214, 58, 0xffb95a, .55); texts(im, 'fredoka', 'fredoka4', 18.5, 12.8, 0x4b3f3b, 0x857973, 0xb0503a); save(im, '1-papel-recortado')

# ------------------------------------------------------------------ 2. crayones
def crayon():
    tooth = noise(1.0, 5); tooth = tooth * .8 + .5 * noise(2.2, 6); im = np.ones((H * S, W * S, 3)); big = (H * S + 900, W * S + 900); base = np.random.default_rng(8).normal(size=big); tex = {}
    def stroke(ang):
        if ang not in tex:
            z = gf(base, (1.5, 24), mode='wrap'); z = z / z.std() + .5 * gf(np.random.default_rng(ang + 100).normal(size=big), (4, 60), mode='wrap') / .013 * .2; M = cv2.getRotationMatrix2D((big[1] / 2, big[0] / 2), ang, 1); z = cv2.warpAffine(z, M, (big[1], big[0]), borderMode=cv2.BORDER_REFLECT); tex[ang] = z[300:300 + H * S, 300:300 + W * S]
        return tex[ang]
    angs = {'soft': 4, 'land': -7, 'title': 50, 'knob': 35, 'button': 60, 'obj': 62}
    for n, (i, g, c, h, k) in enumerate(scene('gochi', 72, 2)):
        if k == 'groove':
            w = Win(g); over(im, w.sl, w.mask(wob(g, .8, .08, n)) * .55 * (tooth[w.sl] > -.5), rgb(c) * .6); continue
        g = wob(g, {'thin': .5, 'tiny': .3, 'leaf': .4, 'ball': .5}.get(k, 1.5), .045, n); w = Win(g); m = w.mask(g); col = rgb(c); col = np.clip(.5 + (col - .5) * 1.25 + .04, 0, 1)
        if k in ('tiny', 'ball'): over(im, w.sl, m, np.ones(3) if k == 'ball' else col * .95)
        z = stroke(angs.get(k, 40) if i not in ('arbol',) else 86)[w.sl]; pres = {'soft': 1.0, 'land': 1.55, 'title': 1.9, 'knob': 1.45, 'leaf': 1.7, 'button': 1.5, 'thin': 2, 'ball': -1.6}.get(k, 1.75)
        if k != 'soft' or n == 0: over(im, w.sl, m * (.93 if k != 'soft' else 1), np.ones(3)) # el papel vuelve a asomar
        else: over(im, w.sl, gf(m, 5) * .75, np.ones(3))
        a = np.clip((z * .55 + tooth[w.sl] * .5 + pres) * .75, 0, 1) * (m if k != 'soft' else gf(m, 3) * (mask(wob(FRAME, 1.6, .05, 1))[w.sl])); over(im, w.sl, a * .95, col)
        if k not in ('soft', 'land', 'thin', 'tiny'):
            for q in range(2 if k not in ('leaf',) else 1):
                gg = wob(g, .9, .07, n * 7 + q); o = gg.boundary.buffer(.75 if k == 'leaf' else 1.05); a = w.mask(o) * np.clip(tooth[w.sl] * .7 + 1.0, 0, 1); over(im, w.sl, a * .85, col * .52 if k != 'ball' else rgb(0x5b4a44))
    y, x = np.mgrid[0:H * S, 0:W * S]
    for j in range(9): # rayitos del farol
        a = math.radians(20 + j * 17.5); q = line([(225 + 15 * math.cos(a), 212 + 13 * math.sin(a)), (225 + 30 * math.cos(a), 212 + 28 * math.sin(a))], 1.3); w = Win(q); over(im, w.sl, w.mask(q) * np.clip(tooth[w.sl] * .6 + 1, 0, 1), rgb(0xffd23f))
    texts(im, 'gochi', 'patrick', 22, 16.5, 0x4b3f3b, 0x857973, 0xc0452e, lambda a: a * np.clip(tooth[:H * S, :W * S] * .35 + 1.05, 0, 1), 'patrick', 0x2f4a1c); save(im, '2-crayones')

# ------------------------------------------------------------------ 3. acuarela
def acuarela():
    hs, ws = H * S, W * S; grain = .6 * noise(1.6, 11)[:hs, :ws] + .4 * noise(3.5, 12)[:hs, :ws]; blot = noise(26, 13); blot2 = noise(9, 14); dx = 2.6 * noise(7, 15) + 1.0 * noise(2.2, 16); dy = 2.6 * noise(7, 17) + 1.0 * noise(2.2, 18); im = np.ones((hs, ws, 3))
    fr = gf(mask(FRAME), 1.0); yy, xx = np.mgrid[0:hs, 0:ws].astype(np.float32); warp = lambda m, w, k: cv2.remap(m.astype(np.float32), (xx[w.sl] - w.x0 + k * dx[w.sl]).astype(np.float32), (yy[w.sl] - w.y0 + k * dy[w.sl]).astype(np.float32), cv2.INTER_LINEAR)
    fw = cv2.remap(mask(FRAME).astype(np.float32), xx + 1.5 * dx[:hs, :ws].astype(np.float32), yy + 1.5 * dy[:hs, :ws].astype(np.float32), cv2.INTER_LINEAR)
    ink = np.zeros((hs, ws))
    for n, (i, g, c, h, k) in enumerate(scene('caveat', 80, 2)):
        w = Win(g, 40); m = w.mask(g); kk = {'soft': 0, 'land': 1.4, 'thin': .25, 'tiny': .2, 'leaf': .4, 'title': .4, 'ball': .25, 'groove': .4}.get(k, .55); oy, ox = rng.integers(0, 380, 2); b = blot[w.y0 + oy:w.y1 + oy, w.x0 + ox:w.x1 + ox]; b2 = blot2[w.y0 + ox // 2:w.y1 + ox // 2, w.x0 + oy // 2:w.x1 + oy // 2]
        if k == 'soft':
            mm = fw[w.sl] * (gf(np.clip(m + .22 * b * (n > 0), 0, 1), 15) if n else 1); mm = np.clip(mm, 0, 1); under = 1.0
        else: mm = warp(m, w, kk) * (fw[w.sl] if k == 'land' else 1); under = .90 if k not in ('land',) else .82
        edge = np.clip(mm - gf(mm, 3.2), 0, 1) * 2; dens = np.clip(.80 + .13 * b + .08 * b2 + (.75 * edge if k != 'soft' else 0) - .05 * grain[w.sl], .15, 1.7) * {'leaf': .95, 'title': 1.15, 'ball': .4, 'thin': 1.2, 'groove': .5}.get(k, 1.0)
        col = np.clip(.5 + (rgb(c) - .5) * 1.18 + .03, .03, 1); pig = np.power(col, dens[..., None] * 1.05); base = im[w.sl] * (1 - under * mm[..., None]) + under * mm[..., None] if k not in ('thin', 'groove') else im[w.sl]; im[w.sl] = base * (1 - mm[..., None]) + (pig if k not in ('thin', 'groove') else base * pig) * mm[..., None]
        if k not in ('soft', 'land', 'thin', 'tiny', 'title', 'leaf', 'groove', 'nido'): ink[w.sl] *= 1 - w.mask(g); o = wob(g, .8, .05, n).boundary.buffer(.48); ink[w.sl] = np.maximum(ink[w.sl], w.mask(o) * np.clip(.75 + .3 * b2, .15, 1))
        elif k == 'leaf': ink[w.sl] *= 1 - w.mask(g) * .9
        elif k == 'nido': ink[w.sl] = np.maximum(ink[w.sl] * (1 - w.mask(g)), w.mask(g.boundary.buffer(.35)) * .8)
    im = im * (1 - ink[..., None] * .8) + rgb(0x3a2b2b) * ink[..., None] * .8
    r = random.Random(5)
    for i in range(70): # salpicaduras
        x, y = r.uniform(20, 740), r.uniform(76, 372); rr = r.choice((.6, .8, 1, 1.6, 2.4)); g = ell(x, y, rr, rr); w = Win(g); im[w.sl] *= 1 - (1 - rgb(r.choice((0xc9572f, 0x64788f, 0xdd8a2e, 0x7a5a45)))) * w.mask(g)[..., None] * .55
    glow(im, 225, 214, 52, 0xffcf7a, .5); im *= (1 + .022 * grain)[..., None]; im = np.clip(im, 0, 1)
    texts(im, 'caveat', 'caveat5', 24, 17.5, 0x4b3f3b, 0x7d706a, 0xb0503a, lambda a: a * .92, None, 0x2f4a1c); save(im, '3-acuarela')

# ------------------------------------------------------------------ 4. fieltro cosido
def fieltro():
    hs, ws = H * S, W * S; n0 = (hs + 400, ws + 400); r = np.random.default_rng(21); fib = np.zeros(n0, np.float32)
    for i in range(52000): # pelitos
        x, y, a, l = r.uniform(0, n0[1]), r.uniform(0, n0[0]), r.uniform(0, 6.28), r.uniform(6, 17); q = a + r.uniform(-.8, .8); p = np.array([[x, y], [x + l * math.cos(a), y + l * math.sin(a)], [x + l * math.cos(a) + l * math.cos(q), y + l * math.sin(a) + l * math.sin(q)]]); cv2.polylines(fib, [(p * 8).astype(np.int32)], False, float(r.choice((-1, 1)) * r.uniform(.4, 1)), 1, cv2.LINE_AA, 3)
    fib = fib / fib.std() * .7 + .45 * noise(1.2, 22) + .4 * noise(14, 23); dx, dy = .75 * noise(1.3, 24), .75 * noise(1.3, 25); yy, xx = np.mgrid[0:hs, 0:ws].astype(np.float32)
    weave = .5 * np.sin(xx * 2 * math.pi / 5) * np.sin(yy * 2 * math.pi / 5) + .35 * noise((.6, 7), 26)[:hs, :ws] * .5 + .35 * noise((7, .6), 27)[:hs, :ws] * .5; im = np.ones((hs, ws, 3)) * (.975 + .022 * weave)[..., None]
    def dashes(g, on=5.2, off=3.6, wd=.85):
        out = []
        for p in polys(g):
            for rg in [p.exterior] + list(p.interiors):
                L_ = rg.length
                if L_ < 14: continue
                k = max(2, round(L_ / (on + off))); st = L_ / k
                for j in range(k): out.append(LineString([rg.interpolate(j * st), rg.interpolate(j * st + on / 2), rg.interpolate(j * st + on)]).buffer(wd))
        return unary_union(out) if out else None
    for n, (i, g, c, h, k) in enumerate(scene('baloo', 66, 2)):
        if k == 'groove': d = dashes(ell(*g.centroid.coords[0], 25, 25), 5, 4, 1); w = Win(g); over(im, w.sl, gf(shift(w.mask(d), 1, 1.5), .8) * .5, np.zeros(3)); over(im, w.sl, w.mask(d), rgb(0xf4ecdc)); continue
        if i == 'cielo' and n: g = g.intersection(FRAME.buffer(-.5))
        w = Win(g, 40); m = w.mask(g)
        if k not in ('thin',): m = cv2.remap(m.astype(np.float32), (xx[w.sl] - w.x0 + dx[w.sl]).astype(np.float32), (yy[w.sl] - w.y0 + dy[w.sl]).astype(np.float32), cv2.INTER_LINEAR).astype(float)
        hh = min(h, 2.4) * S * (.8 if k != 'leaf' else .6) + .8; sh = gf(shift(m, hh * .55, hh * .9), hh * .8); over(im, w.sl, sh * .42, rgb(0x2b2030))
        oy, ox = rng.integers(0, 380, 2); tx = fib[w.y0 + oy:w.y1 + oy, w.x0 + ox:w.x1 + ox]; pil = gf(m, 4.5) if k not in ('thin', 'tiny') else m; body = rgb(c) * (.80 + .26 * np.clip(pil, 0, 1) ** 1.5 + .075 * tx)[..., None] + .02
        if k == 'nido' or k == 'thin': body = rgb(c) * (1 + .22 * np.sin((xx[w.sl] + yy[w.sl]) * 1.1))[..., None]
        over(im, w.sl, m, np.clip(body, 0, 1))
        if k in ('land', 'obj', 'title', 'knob', 'button') and i not in ('hamaca', 'asiento', 'farol', 'manija', 'panza') or n == 0:
            ins = g.buffer(-(3.6 if k in ('knob', 'button') or i in ('nube', 'ampli') else 2.1 if k == 'title' else 3.0)); d = dashes(ins, *((3.2, 3.4, .55) if k == 'title' or i in ('pajaro', 'ala', 'rejilla') else (5.2, 3.6, .85)))
            if d is not None and not d.is_empty:
                dm = w.mask(d); lum = rgb(c).mean(); tc = np.clip(rgb(c) * 1.45 + .16, 0, 1) if lum < .62 else rgb(c) * .62; over(im, w.sl, gf(shift(dm, .8, 1.6), .9) * .5, np.zeros(3)); over(im, w.sl, dm, tc)
    glow(im, 225, 214, 50, 0xffb95a, .38); texts(im, 'baloo', 'baloo5', 18.5, 13, 0x4b3f3b, 0x7d706a, 0xb0503a); save(im, '4-fieltro-cosido')

# ------------------------------------------------------------------ plano, base de riso y pixel
def flat(sc, pal=lambda i, c, k: c, line_=0):
    im = np.ones((H * S, W * S, 3))
    for n, (i, g, c, h, k) in enumerate(sc):
        w = Win(g); c = rgb(pal(i, c, k)) * (.72 if k == 'groove' else 1); over(im, w.sl, w.mask(g), c)
        if line_ and k not in ('soft', 'land', 'thin', 'tiny', 'groove', 'leaf', 'title', 'nido', 'glow'): over(im, w.sl, w.mask(g.boundary.buffer(line_)), rgb(0x2f2a3a))
    return im

# ------------------------------------------------------------------ 5. afiche en risografia
def afiche():
    hs, ws = H * S, W * S; im = flat(scene('bowlby', 50, 2), line_=1.0); y, x = np.mgrid[0:hs, 0:ws].astype(float); fr = mask(FRAME)
    t = np.clip((y / S - 84) / 178, 0, 1) # cielo en degrade continuo, para que luzca la trama
    sk = np.zeros((hs, ws));
    for (i, g, c, h, k) in scene('bowlby', 50, 2):
        if k == 'soft': sk = np.maximum(sk, mask(g, aa=1))
        else: sk *= 1 - mask(g, aa=1)
    st = [rgb(q) for q in (0x3f6aa0, 0xa58fa8, 0xf0957a, 0xffcb6b)]; tt = t * 2.999; j = tt.astype(int); f = (tt - j)[..., None]; grad = np.array(st)[j] * (1 - f) + np.array(st)[np.minimum(j + 1, 3)] * f; edge = gf(sk, .5) * (sk > 0); im = im * (1 - edge[..., None]) + grad * edge[..., None]
    for q in (ell(340, 212, 62, 32),): a_ = gf(mask(q), 14) * .62; im = im * (1 - a_[..., None]) + a_[..., None]
    y0 = (y / S - 214) ; d = np.hypot(x / S - 225, y0); im = 1 - (1 - im) * (1 - (np.exp(-(d / 40) ** 2) * .5 * fr)[..., None] * rgb(0xffc040))
    inks = np.array([rgb(0xf2553a), rgb(0x24508c), rgb(0xffc62e)]); A = -np.log(np.clip(inks, .02, 1)).T; B = -np.log(np.clip(im, .03, 1)).reshape(-1, 3); Z = np.full((B.shape[0], 3), .3); G = A.T @ A; Q = B @ A; Lp = np.linalg.eigvalsh(G)[-1]
    for _ in range(120): Z = np.clip(Z - (Z @ G - Q) / Lp, 0, 1)
    Z = Z.reshape(hs, ws, 3); out = np.ones((hs, ws, 3)); g1, g2 = noise(.7, 31)[:hs, :ws], noise(9, 32)[:hs, :ws]
    for q, (ang, (ox, oy)) in enumerate(((75, (2.4, -1.4)), (15, (0, 0)), (45, (-2.2, 1.8)))):
        a = math.radians(ang); per = 5.4; u = (x * math.cos(a) + y * math.sin(a)) * 2 * math.pi / per; v = (-x * math.sin(a) + y * math.cos(a)) * 2 * math.pi / per; scr = .5 + .25 * (np.cos(u) + np.cos(v)); z = shift(Z[..., q], ox, oy); dot = np.clip((z * 1.12 - scr) * 5 + .5, 0, 1); dot = np.where(z > .86, 1, np.where(z < .05, 0, dot)); dot = dot * np.clip(.95 + .05 * g2 - .13 * np.clip(g1 - .9, 0, 2), 0, 1); out *= 1 - (1 - inks[q]) * dot[..., None]
    texts(out, 'overpass', 'overpass6', 17.5, 12.2, 0x24508c, 0x24508c, 0xe0452c, lambda a: a * np.clip(1.02 - .10 * np.clip(g1 - .8, 0, 2), 0, 1), 'bowlby', 0x1c3f70); save(out, '5-afiche-de-recital')

# ------------------------------------------------------------------ 6. pixel art
def pixel():
    w, h, s = W // 2, H // 2, .5; im = np.ones((h, w, 3)); bay = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 + .03; by = np.tile(bay, (h // 4 + 1, w // 4 + 1))[:h, :w]; y, x = np.mgrid[0:h, 0:w]; M = lambda g: mask(g, s, 4) > .5
    fr = M(FRAME); pal = [rgb(q) for q in (0x3d4f7c, 0x6f6a9c, 0xb87a9a, 0xe99a86, 0xfcc98a, 0xffe3a6)]; t = np.clip((y * 2 - 84) / 176, 0, .999) * 5; j = (t.astype(int) + ((t % 1) > by)).clip(0, 5); im[fr] = np.array(pal)[j][fr]; D = rgb(0x2a2238)
    for n, (i, g, c, hh, k) in enumerate(scene('fredoka', 60, 2)):
        if k == 'soft': continue
        m = M(g); c = np.clip(.5 + (rgb(c) - .5) * 1.22 + .02, 0, 1); c = np.round(c * 15) / 15
        if k in ('thin', 'tiny', 'groove') and i not in ('gota',): m = mask(g, s, 4) > (.33 if i != 'cables' else .22)
        if k == 'groove': im[m] = im[m] * .78; continue
        im[m] = c
        if k == 'land':
            lo = m & (y * 2 > g.bounds[1] + 22) & (by > .72); im[lo] = c * .84; tp = m & ~np.roll(m, 1, 0); im[tp] = np.clip(c * 1.22, 0, 1); continue
        if k in ('obj', 'knob', 'button', 'title', 'ball') and i not in ('panza', 'rejilla', 'ala'):
            er = lambda a, dy, dx: a & ~np.roll(np.roll(a, dy, 0), dx, 1)
            if k in ('knob',) or i in ('nube', 'arbol', 'pajaro'): x0, y0, x1, y1 = [q / 2 for q in g.bounds]; f = ((x - x0) / (x1 - x0) + (y - y0) / (y1 - y0)) / 2; im[m & (f > .55 + .25 * by)] = c * .82
            hi = er(m, 1, 0) | er(m, 0, 1); lo = er(m, -1, 0) | er(m, 0, -1); im[lo] = c * .68; im[hi] = np.clip(c * 1.2 + .06, 0, 1)
            if k != 'title': o = cv2.dilate(m.astype('uint8'), cv2.getStructuringElement(cv2.MORPH_CROSS, (3, 3))).astype(bool) & ~m; im[o] = D
        if k == 'leaf': im[m & ~np.roll(m, -1, 0)] = c * .74
    d = np.hypot(x * 2 - 225, y * 2 - 213); a = fr & (d < 46) & (np.exp(-(d / 24) ** 2) > by); im[a] = np.clip(im[a] * .55 + rgb(0xffd277) * .5, 0, 1)
    im = np.repeat(np.repeat(im, 4, 0), 4, 1)
    def t_(s_, x_, y_, k, col, sh=None): # letra de pixeles: k = tamano del pixel
        f = ImageFont.truetype(F + 'tiny5.ttf', 8); a = Image.new('L', (200, 20), 0); ImageDraw.Draw(a).fontmode = '1'; dd = ImageDraw.Draw(a); dd.fontmode = '1'; dd.text((4, 4), s_, font=f, fill=255); bb = a.getbbox(); b = np.asarray(a.crop(bb)) > 127; b = np.repeat(np.repeat(b, k, 0), k, 1); X = int(x_ * 2 - b.shape[1] / 2) // k * k; Yb = {}; Y = int(y_ * 2 - 5 * k / 2) // k * k + (bb[1] - ref) * k
        for c_, o in (((sh, k),) if sh is not None else ()) + ((col, 0),): v = im[Y + o:Y + o + b.shape[0], X + o:X + o + b.shape[1]]; v[b[:v.shape[0], :v.shape[1]]] = rgb(c_)
    f = ImageFont.truetype(F + 'tiny5.ttf', 8); q = Image.new('L', (40, 20), 0); dd = ImageDraw.Draw(q); dd.fontmode = '1'; dd.text((4, 4), 'H', font=f, fill=255); ref = q.getbbox()[1]
    for X_, a_, b_ in LAB: t_(a_, X_, 489, 4 if len(a_) < 11 else 4, 0xc23b2a if 'Juno' in a_ else 0x2a2238); t_(b_, X_, 510, 3, 0x6a6078)
    t_('I', 562, 431, 6, 0x2a2238); t_('II', 608, 431, 6, 0x2a2238); t_('C', 340, 198, 10, 0x24491c); t_('¡ahí está!', 340, 226, 4, 0x24491c); t_('ampli', 474, 354, 4, 0xfff3d6, 0x2a2238)
    for i, l in enumerate('FACGCE'): t_(l, 231 + i * 32, 334, 8 if i == 4 else 6, 0xc8f07a if i == 4 else 0xfff3d6, 0x24331c)
    save(im, '6-pixel-art')

if __name__ == '__main__':
    T = dict(papel=papel, crayon=crayon, acuarela=acuarela, fieltro=fieltro, afiche=afiche, pixel=pixel)
    for a in sys.argv[1:] or T: T[a]()
