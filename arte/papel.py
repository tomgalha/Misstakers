# Recorta en papel todas las piezas que usa el plugin:  python3 papel.py ../assets
import os, sys, math, random
import numpy as np
from PIL import Image
import estilos as E
from estilos import *
OUT = sys.argv[1] + '/'
fib = .55 * noise(.8, 1) + .45 * noise((.6, 5), 2) + .25 * noise(30, 3)

def paint(shapes, w, h, name, seed=0, fade=5):
    """shapes: (geom, color, altura, sombra?)  -> PNG transparente, a 2x"""
    E.W, E.H = w, h; r = random.Random(100 + seed); C = np.zeros((h * S, w * S, 3)); A = np.zeros((h * S, w * S))
    def lay(sl, a, col): C[sl] = C[sl] * (1 - a[..., None]) + col * a[..., None]; A[sl] = A[sl] * (1 - a) + a # premultiplicado
    for n, (g, c, hh, snip) in enumerate(shapes):
        if snip: g = wob(g, .5, .07, seed * 31 + n).simplify(.55)
        q = Win(g, 40); m = q.mask(g); oy, ox = r.randrange(380), r.randrange(380); tx = fib[q.y0 + oy:q.y1 + oy, q.x0 + ox:q.x1 + ox]; z = hh * S
        for off, bl, al in ((z * .7, z * .55 + .2, .34), (z * 1.7, z * 1.9 + .2, .20)): lay(q.sl, np.clip(gf(shift(m, off * .75, off), bl) * al, 0, 1), rgb(0x2b2030))
        e, e2 = np.clip(m - shift(m, 1.3, 1.6), 0, 1), np.clip(m - shift(m, -1.3, -1.6), 0, 1); lay(q.sl, m, np.clip(np.clip(rgb(c) * 1.06 + .02, 0, 1) * (1 + .045 * tx[..., None]) + .30 * e[..., None] - .13 * e2[..., None], 0, 1))
    y, x = np.mgrid[0:h * S, 0:w * S]; f = np.clip(np.minimum.reduce([x, y, w * S - 1 - x, h * S - 1 - y]) / (fade * S), 0, 1); C *= f[..., None]; A *= f
    out = np.dstack([np.divide(C, A[..., None], out=np.zeros_like(C), where=A[..., None] > 1e-4), A]); Image.fromarray((np.clip(out, 0, 1) * 255 + .5).astype('uint8'), 'RGBA').save(OUT + name + '.png', optimize=True); E.W, E.H = 760, 530

# ---- pajaro: 104 x 92, patas en (48, 66), mira a la derecha
def pajaro(modo, v):
    s = []; canta = modo == 'canta'; OR = 0xe09a35
    s.append((unary_union([line([(x, 58), (x, 65.5), (x + 4.5, 65.5)], 1.05) for x in (43, 50)]), OR, .5, False))
    cola = Polygon([(12, 36 if canta else 42), (34, 40), (34, 55), (13, 45 if canta else 52)]).buffer(2)
    s.append((unary_union([ell(45, 47, 21, 15.5, 12), ell(60, 31, 12.5, 12), Polygon([(40, 34), (56, 24), (66, 42), (50, 54)]), cola]).buffer(3).buffer(-3), 0x6d92b0, 1.5, True)); s.append((ell(55, 50, 11, 9.5, 20), 0xeadfcf, .4, True))
    s.append((ell(37, 41 if canta else 45, 14, 7.5, -26 if canta else 10), 0x4f728e, .8, True))
    pico = unary_union([Polygon([(70, 25), (82, 18), (72, 30)]), Polygon([(71, 31), (81, 34), (69, 35)])]) if canta else Polygon([(70, 26), (82, 33 if modo == 'pajaro' else 35), (69, 35)])
    s.append((pico.buffer(.8), OR, .7, False))
    ojo = ell(64, 29, 2.3, 2.5) if modo == 'pajaro' else line(arc(63.5, 30 if canta else 28.5, 3.8, 3.1, 200 if canta else 20, 340 if canta else 160), 1.3); s.append((ojo, 0x3d3432, .15, False))
    if modo == 'pajaro': s.append((ell(64.8, 28, .7, .7), 0xffffff, .02, False))
    paint(s, 104, 92, f'{modo}{v}', v)
# ---- nube: 176 x 126
def nube(llueve, v):
    o = lambda x: x - 540; p = lambda y: y - 72; k = 0x3d3432
    s = [(unary_union([ell(o(628), p(140), 55, 22), ell(o(598), p(130), 27, 24), ell(o(631), p(116), 30, 27), ell(o(660), p(130), 26, 22)]).buffer(4).buffer(-4), 0x9db5c9 if llueve else 0xd9dde2, 2.6, True)]
    for x in (67, 113): s.append((ell(x, 65, 5, 3.4), 0xd9a093, .2, False))
    if llueve: c = [line(arc(76, 58, 5, 4.5, 200, 340), 1.4), line(arc(104, 58, 5, 4.5, 200, 340), 1.4), line(arc(90, 64, 4, 3.6, 20, 160), 1.3)]
    else: c = [line(arc(76, 55, 5, 3.8, 15, 165), 1.4), line(arc(104, 55, 5, 3.8, 15, 165), 1.4), line([(70.5, 50), (78, 46.5)], 1.3), line([(102, 46.5), (109.5, 50)], 1.3), line(arc(90, 71, 4.5, 3.6, 200, 340), 1.3)]
    s.append((unary_union(c), k, .15, False)); paint(s, 176, 126, f'{"llueve" if llueve else "nube"}{v}', 10 + v)
for v in range(3):
    for m in ('pajaro', 'canta', 'duerme'): pajaro(m, v)
    nube(False, v); nube(True, v)
# ---- nido, gota, bolita, botones
R = random.Random(7); cs = (0xa98457, 0x8c6a48, 0xc2a06c); s = []
for i in range(6):
    for q in (-1, 1): hw = 34 - i * 3.2; y = 22 + i * 4.3; s.append((line([(65 - q * hw, y - 3 + R.uniform(-1.5, 1.5)), (65, y + 2.5), (65 + q * hw * .5, y + R.uniform(-2, 2))], 2.4), cs[(i * 2 + (q > 0)) % 3], .8, False))
paint(s, 130, 70, 'nido')
paint([(Polygon([(18, 13)] + arc(18, 23, 4.6, 4.8, -25, 205)).buffer(.6), 0x7391a8, .8, False)], 40, 44, 'gota'); paint([(ell(22, 22, 7.5, 7.5), 0xf4ecdc, 1.4, False)], 44, 44, 'bolita')
for i in range(2):
    for on in (0, 1): paint([(rbox(11, 17, 49, 63, 6), (0xd97b3c if i else 0xe3b341) if on else 0xeadfcf, .9 if on else 2.4, True), (ell(30, 9, 4, 4), 0xff6a3a if on else 0x8a5a50, .6, False)], 60, 76, f'boton{i + 1}{"si" if on else "no"}', i, 3)
aro = ell(22, 22, 13.5, 13.5).difference(unary_union([ell(22 + 7.8 * math.cos(q), 22 + 7.8 * math.sin(q), 3.6, 3.6) for q in (0.5, 2.6, 4.7)])); paint([(aro, 0xeadfcf, .5, False), (ell(22, 22, 3, 3), 0x5a4550, .4, False)], 44, 44, 'carrete')
# ---- fondo: la escena sin nada de lo que se mueve
todo = E.scene; quita = {'pajaro', 'panza', 'ala', 'pico', 'ojo', 'nido', 'nube', 'cachete', 'cara', 'gota', 'bolita', 'boton', 'led', 'asiento', 'cadena'}
textos = unary_union([box(422, 341, 526, 366), box(210, 314, 426, 362), box(244, 184, 416, 242)]) # aca van letras: ni hojas ni pasto
E.scene = lambda *a: [q for q in todo(*a) if q[0] not in quita and not (q[0] in ('hoja', 'pastito') and q[1].intersects(textos))]; E.texts = lambda *a, **k: None
hoy = E.scene
def guardar(n): E.save = lambda im, _: Image.fromarray((np.clip(im, 0, 1) * 255 + .5).astype('uint8')).save(OUT + n + '.png', optimize=True)
E.rng = np.random.default_rng(3); guardar('fondo'); E.papel()
# la misma escena, de noche: solo cambian los colores del cuadro
CIELO = [0x1c2746, 0x2b3160, 0x433e74, 0x604f84, 0x80658c]; FIJO = {'titulo', 'perilla', 'surco', 'luz'}
def noche(*a):
    out = []; k = 0
    for i, g, c, h, t in hoy(*a):
        if i == 'cielo': c = CIELO[k]; k += 1
        elif i not in FIJO:
            f = {'lomas': (.42, .45, .72), 'campo': (.50, .52, .78), 'pasto': (.50, .58, .82), 'hoja': (.66, .60, .74)}.get(i, (.62, .62, .82)); q = rgb(c) * np.array(f); c = (int(q[0] * 255) << 16) | (int(q[1] * 255) << 8) | int(q[2] * 255)
        out.append((i, g, c, h, t))
    return out
E.scene = noche; brillo = E.glow
def glow2(im, cx, cy, r, col, k): brillo(im, cx, cy, r * 1.35, col, .85); brillo(im, 474, 318, 40, 0xff9a5a, .25)
E.glow = glow2; E.rng = np.random.default_rng(3); guardar('noche'); E.papel()
r_ = random.Random(12); est = []
def estrella(x, y, r): return Polygon([(x + (r if q % 2 == 0 else r * .42) * math.sin(q * math.pi / 5), y - (r if q % 2 == 0 else r * .42) * math.cos(q * math.pi / 5)) for q in range(10)])
for x, y, r in ((214, 100, 4.5), (246, 122, 3), (232, 146, 3.4), (276, 96, 3), (338, 98, 4.2), (372, 124, 3), (398, 94, 3.2), (352, 146, 2.6), (524, 98, 3.6), (536, 122, 2.8), (700, 100, 3.2), (706, 166, 3), (548, 160, 3.2), (672, 178, 2.8)): est.append((af.rotate(estrella(x, y, r), r_.uniform(-20, 20)), 0xf6e3a8, .5, False))
paint(est, 760, 530, '_estrellas'); n = Image.open(OUT + 'noche.png').convert('RGBA'); n.alpha_composite(Image.open(OUT + '_estrellas.png')); n.convert('RGB').save(OUT + 'noche.png', optimize=True); os.remove(OUT + '_estrellas.png')
# ---- sol, luna, hamaca (gira desde 30,12) y etiqueta de presets
rayos = unary_union([Polygon([(22 + 12 * math.cos(t - .2), 22 + 12 * math.sin(t - .2)), (22 + 17.5 * math.cos(t), 22 + 17.5 * math.sin(t)), (22 + 12 * math.cos(t + .2), 22 + 12 * math.sin(t + .2))]) for t in [math.pi * q / 5 for q in range(10)]])
paint([(rayos, 0xe8a13c, .5, False), (ell(22, 22, 11.5, 11.5), 0xf3c552, 1, True)], 44, 44, 'sol', 0, 3); paint([(ell(21, 21, 13.5, 13.5).difference(ell(28, 17, 11.5, 11.5)), 0xf6e9c4, 1.2, False)], 44, 44, 'luna', 0, 3)
paint([(unary_union([line([(21, 12), (21, 84)], .95), line([(39, 12), (39, 84)], .95)]), 0xc4b8ac, .6, False), (line([(19, 84), (41, 84)], 3.1), 0x4d6a86, 1, False)], 60, 100, 'columpio', 0, 3)
paint([(rbox(8, 14, 180, 44, 8), 0xefe4d0, 1.1, True)], 190, 56, 'etiqueta', 3, 3)
