#!/usr/bin/env python3
# The things in RetroBench3D's scene: b/models.h. The letters are traced from retro32.png (without the Christmas hat, as logos.py draws it).
import numpy as np, math
from PIL import Image, ImageDraw
src = open('logos.py').read(); ns = {}; exec(src[:src.index("out = [pack('LOGO_R'")], ns); m = ns['m'] > .5; ys, xs = np.nonzero(m); m = np.pad(m[ys.min():ys.max() + 1, xs.min():xs.max() + 1], 2); H, W = m.shape
SKY, SEA, GREEN, RED, GREY, WOOD, BLUE, GOLD = range(8)
CELL = dict(grass=(0, 64), coach=(32, 64), hull=(64, 64), brick=(96, 64), cabins=(0, 96), iron=(32, 96), crate=(64, 96), gravel=(96, 96))
L = np.array([-.45, .7, -.55]); L = L / np.linalg.norm(L); parts = []; objs = {}
class Part:
    def __init__(s, layer, sort=0): s.v = []; s.f = []; s.layer = layer; s.sort = sort; parts.append(s)
    def vert(s, p):
        p = tuple(int(round(c)) for c in p)
        if p not in s.v: s.v.append(p)
        return s.v.index(p)
    def face(s, pts, out, col, uv=None, flags=0):
        a = [np.array(p, float) for p in pts]; n = np.cross(a[1] - a[0], a[2] - a[0]); k = np.linalg.norm(n)
        if k < 1e-6: return
        n /= k
        if n @ np.array(out, float) < 0: pts = pts[::-1]; n = -n; uv = uv and uv[::-1]
        li = max(0, n @ L); 
        if uv: s.f.append((len(pts), 255, int(round(7 - 7 * li)) | flags, [s.vert(p) for p in pts], uv))
        else: s.f.append((len(pts), col * 32 + int(round(6 + 25 * li)), 0, [s.vert(p) for p in pts], [(0, 0)] * 4))
    def tex(s, pts, out, cell, rep=1):          # pts: bottom left, bottom right, top right, top left
        x, y = CELL[cell]; a, b, c, d = (np.array(p, float) for p in pts); q = [(x, y + 31), (x + 31, y + 31), (x + 31, y), (x, y)]
        for i in range(rep): s.face([tuple(a + (b - a) * i / rep), tuple(a + (b - a) * (i + 1) / rep), tuple(d + (c - d) * (i + 1) / rep), tuple(d + (c - d) * i / rep)], out, 0, list(q))
    def box(s, x0, x1, y0, y1, z0, z1, side, top, rep=1, end=None, rz=1):
        def put(p, o, mat, r):
            if isinstance(mat, str): s.tex(p, o, mat, r)
            else: s.face(p, o, mat)
        put([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], (0, 0, -1), side, rep); put([(x1, y0, z1), (x0, y0, z1), (x0, y1, z1), (x1, y1, z1)], (0, 0, 1), side, rep)
        end = side if end is None else end; put([(x0, y0, z1), (x0, y0, z0), (x0, y1, z0), (x0, y1, z1)], (-1, 0, 0), end, rz); put([(x1, y0, z0), (x1, y0, z1), (x1, y1, z1), (x1, y1, z0)], (1, 0, 0), end, rz)
        put([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], (0, 1, 0), top, rep)
    def tube(s, a, b, r, r2, col, cap, n=8, side=None):   # from a to b
        a, b = np.array(a, float), np.array(b, float); d = (b - a) / np.linalg.norm(b - a); u = np.cross(d, (0, 0, 1) if abs(d[2]) < .9 else (0, 1, 0)); u /= np.linalg.norm(u); w = np.cross(d, u); c = lambda i: u * math.cos(2 * math.pi * (i + .5) / n) + w * math.sin(2 * math.pi * (i + .5) / n)
        for i in range(n): s.face([tuple(a + c(i) * r), tuple(a + c(i + 1) * r), tuple(b + c(i + 1) * r2), tuple(b + c(i) * r2)], c(i + .5), col)
        s.face([tuple(b + c(i) * r2) for i in range(n)], d, cap); s.face([tuple(a + c(i) * r) for i in range(n)], -d, cap)
def obj(name): objs[name] = [len(parts), 0]
def end(name): objs[name][1] = len(parts) - objs[name][0]
# --- the logo: outlines of the letters
nxt = {}
for y in range(1, H - 1):
    for x in range(1, W - 1):
        if m[y, x]:
            for a, b, q in (((x, y), (x + 1, y), m[y - 1, x]), ((x + 1, y), (x + 1, y + 1), m[y, x + 1]), ((x + 1, y + 1), (x, y + 1), m[y + 1, x]), ((x, y + 1), (x, y), m[y, x - 1])):
                if not q: nxt.setdefault(a, []).append(b)
loops = []
while nxt:
    s = next(iter(nxt)); loop = [s]; p = s
    while True:
        q = nxt[p].pop(); 
        if not nxt[p]: del nxt[p]
        p = q
        if p == s: break
        loop.append(p)
    if len(loop) > 24: loops.append(loop)
def simple(p, tol):
    a, b = np.array(p[0], float), np.array(p[-1], float); q = np.array(p, float); d = b - a; k = np.hypot(*d); e = np.abs(d[0] * (q[:, 1] - a[1]) - d[1] * (q[:, 0] - a[0])) / k if k else np.hypot(*(q - a).T); i = int(e.argmax())
    return simple(p[:i + 1], tol)[:-1] + simple(p[i:], tol) if e[i] > tol else [p[0], p[-1]]
polys = []
for l in loops:
    i = max(range(len(l)), key=lambda i: l[i][0] + l[i][1]); l = l[i:] + l[:i]; k = max(range(len(l)), key=lambda i: math.hypot(l[i][0] - l[0][0], l[i][1] - l[0][1])); polys.append(simple(l[:k + 1], 1.5)[:-1] + simple(l[k:] + l[:1], 1.5)[:-1])
TW, TH = 128, round(128 * H / W); S = 8; big = np.zeros((TH * S, TW * S), bool)
for p in polys: i = Image.new('1', (TW * S, TH * S)); ImageDraw.Draw(i).polygon([(x * TW * S / W, y * TH * S / H) for x, y in p], fill=1); big ^= np.array(i)
mask = big.reshape(TH, S, TW, S).mean((1, 3)) > .5; assert TH <= 64; Image.fromarray((mask * 255).astype(np.uint8)).save('b/logo3d.png')
LW, D = 860, 45; k = LW / W; LH = H * k; Y0 = 66; X = lambda x: x * k - LW / 2; Y = lambda y: Y0 + LH - y * k
obj('LOGO'); b = Part(0); b.box(-470, 470, 0, 60, -80, 80, 'brick', GREY, 8, None, 2)
groups = []
for p in sorted(polys, key=lambda p: min(x for x, y in p)):
    if groups and len(groups[-1]) + len(p) < 60: groups[-1] += [(p, i) for i in range(len(p))]
    else: groups.append([(p, i) for i in range(len(p))])
for g in groups:
    s = Part(1, 1)
    for p, i in g:
        (xa, ya), (xb, yb) = p[i], p[(i + 1) % len(p)]; n = (yb - ya, -(xb - xa)); q = [(X(xa), Y(ya), -D), (X(xb), Y(yb), -D), (X(xb), Y(yb), D), (X(xa), Y(ya), D)]; s.face(q, (n[0], -n[1], 0), BLUE)
for z, o in ((-D, -1), (D, 1)):
    s = Part(2)
    for j in range(2):
        for i in range(4):
            x0, x1, y0, y1 = i * 32, i * 32 + 32, j * TH / 2, (j + 1) * TH / 2; P = lambda u, v: (u / 128 * LW - LW / 2, Y0 + LH - v / TH * LH, z)
            e = lambda u, v: (min(int(u), 127), min(int(v), TH - 1)); s.face([P(x0, y1), P(x0, y0), P(x1, y0), P(x1, y1)], (0, 0, o), 0, [e(x0, y1), e(x0, y0), e(x1, y0), e(x1, y1)], 128)
end('LOGO')
# --- the train: x is forward, 0 the middle of the rails
def wheels(x, r):
    for q in x:
        for z in (-31, 31): s = Part(1); s.tube((q, r + 4, z - 3), (q, r + 4, z + 3), r, r, GREY, RED)
obj('LOCO'); s = Part(0); s.box(-100, 100, 26, 40, -28, 28, RED, GREY); s = Part(1); s.tube((-30, 66, 0), (92, 66, 0), 27, 27, GREEN, GREY); s = Part(2); s.box(-98, -34, 40, 104, -32, 32, 'iron', RED, 1)
for x, h, r in ((74, 118, 9), (40, 102, 8), (6, 104, 10)): s = Part(1); s.tube((x, 88, 0), (x, h, 0), r, r + (4 if x == 74 else 0), GOLD if x != 74 else GREY, GREY, 6)
s = Part(0); s.tube((100, 33, -18), (108, 33, -18), 7, 7, GREY, GREY, 6); s = Part(0); s.tube((100, 33, 18), (108, 33, 18), 7, 7, GREY, GREY, 6); wheels((-70, -24, 22), 20); wheels((70,), 13); end('LOCO')
obj('TENDER'); s = Part(0); s.box(-52, 52, 24, 76, -30, 30, 'iron', GREY); s = Part(1); s.box(-40, 40, 76, 88, -22, 22, GREY, GREY); wheels((-32, 32), 14); end('TENDER')
obj('COACH'); s = Part(0); s.box(-104, 104, 22, 96, -31, 31, 'coach', GREY, 4); s = Part(2); s.box(-100, 100, 96, 106, -24, 24, GREY, GREY); wheels((-70, 70), 14); end('COACH')
# --- the ships: x is forward
def ship(name, l, w, h, mat, rep):
    obj(name); s = Part(0, 1); deck = [(-l, -w * .6), (-l * .9, -w), (l * .55, -w), (l * .82, -w * .55), (l, 0)]; keel = [(-l * .9, -w * .4), (-l * .85, -w * .7), (l * .5, -w * .7), (l * .75, -w * .35), (l * .88, 0)]; low = -h
    for sg in (1, -1):
        for i in range(4):
            a, b, c, d = deck[i], deck[i + 1], keel[i + 1], keel[i]; p = [(d[0], low, sg * d[1]), (c[0], low, sg * c[1]), (b[0], h, sg * b[1]), (a[0], h, sg * a[1])]; out = ((b[1] - a[1]) / w if i else -.4, -.1, -sg)
            if i == 3: out = (.6, 0, -sg)
            s.tex(p, out, mat, rep if i == 1 else 1)
    s.tex([(-l * .9, low, -w * .4), (-l * .9, low, w * .4), (-l, h, w * .6), (-l, h, -w * .6)], (-1, 0, 0), mat)
    s.face([(x, h, z) for x, z in deck[:4]] + [(x, h, -z) for x, z in deck[3::-1]], (0, 1, 0), WOOD); s.face([(deck[3][0], h, deck[3][1]), (l, h, 0), (deck[3][0], h, -deck[3][1])], (0, 1, 0), WOOD); return h
h = ship('LINER', 520, 70, 70, 'hull', 6); s = Part(1); s.box(-360, 270, h, h + 34, -54, 54, 'cabins', GREY, 6); s = Part(2); s.box(-310, 220, h + 34, h + 62, -42, 42, 'cabins', GREY, 5)
for x in (-210, -70, 70, 190)[:4]: s = Part(3); s.tube((x, h + 62, 0), (x - 12, h + 140, 0), 24, 22, GOLD, GREY)
s = Part(1); s.tube((380, h, 0), (380, h + 170, 0), 4, 3, WOOD, WOOD, 4); end('LINER')
h = ship('FREIGHTER', 360, 62, 60, 'iron', 3); s = Part(1); s.box(-310, -200, h, h + 100, -48, 48, 'cabins', GREY, 2); s = Part(2); s.tube((-255, h + 100, 0), (-255, h + 150, 0), 20, 18, RED, GREY)
for x in (-160, -60, 40, 140): s = Part(1); s.box(x, x + 84, h, h + (56 if x != 40 else 30), -44, 44, 'crate', WOOD, 1)
end('FREIGHTER')
obj('TREE'); s = Part(0); s.tube((0, 0, 0), (0, 40, 0), 9, 7, WOOD, WOOD, 4); s = Part(1); s.tube((0, 34, 0), (0, 150, 0), 48, 3, GREEN, GREEN, 6); end('TREE')
out = '/* made by models.py */\nstatic const struct face { u8 n, col, sub, i[8], uv[8]; } FACES[] = {\n'; V = []; F = 0; P = []
for p in parts:
    assert len(p.v) <= 250; c = np.array(p.v).mean(0).round().astype(int); P.append('{%d,%d,%d,%d,%d,%d,{%d,%d,%d}}' % (len(V), len(p.v), F, len(p.f), p.layer, p.sort, *c)); V += p.v; F += len(p.f)
    for n, col, sub, i, uv in p.f: out += '{%d,%d,%d,{%s},{%s}},\n' % (n, col, sub, ','.join(map(str, i + [0] * (8 - n))), ','.join('%d,%d' % (u, v) for u, v in uv[:4]))
out += '};\nstatic const s16 VERTS[][3] = {%s};\n' % ','.join('{%d,%d,%d}' % v for v in V); out += 'static const struct part3 { u16 v, nv, f, nf; u8 layer, sort; s16 c[3]; } PARTS[] = {%s};\n' % ','.join(P); out += 'enum { %s };\nstatic const u8 OBJS[][2] = {%s};\n' % (', '.join('O_' + n for n in objs), ','.join('{%d,%d}' % tuple(o) for o in objs.values()))
out += '#define LOGO3D_H %d\nstatic const u8 LOGO3D[] = {%s};\n' % (TH, ','.join(map(str, np.packbits(mask, axis=1).ravel()))); open('b/models.h', 'w').write(out); print('models:', len(V), 'points', F, 'faces', len(parts), 'parts', 'logo', TH, sum(map(len, polys)))
