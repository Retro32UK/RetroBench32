# TerribleFire's logo as flat pieces for burn.c: b/flame3d.h. Outlines from the picture, made simpler, cut into triangles.
from PIL import Image, ImageFilter
import numpy as np
a = np.array(Image.open('terriblefire.png').convert('RGBA')).astype(int); op = a[..., 3] > 128; black = op & (a[..., :3].max(2) < 70); g = a[..., 1]; H, W = op.shape
def fill(m):        # what the outside cannot reach
    out = np.zeros((H + 2, W + 2), bool); st = [(0, 0)]; p = np.pad(m, 1)
    while st:
        y, x = st.pop()
        if 0 <= y < H + 2 and 0 <= x < W + 2 and not out[y, x] and not p[y, x]: out[y, x] = True; st += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    return ~out[1:-1, 1:-1]
def parts(m):
    m = m.copy(); r = []
    while m.any():
        y, x = np.argwhere(m)[0]; st = [(y, x)]; q = np.zeros_like(m)
        while st:
            y, x = st.pop()
            if 0 <= y < H and 0 <= x < W and m[y, x]: m[y, x] = False; q[y, x] = True; st += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
        r.append(q)
    return sorted(r, key=lambda q: -q.sum())
def outline(m):         # round the edge, clockwise on the screen
    p = np.pad(m, 1); y, x = np.argwhere(p)[0]; pos = (x, y); d = 0; r = [pos]; D = [(1, 0), (0, 1), (-1, 0), (0, -1)]
    cell = lambda q, k: p[q[1] + (0, 0, -1, -1)[k], q[0] + (0, -1, -1, 0)[k]]       # the point to the right of an edge that leaves q in direction k
    while True:
        for t in (3, 0, 1, 2):
            k = (d + t) & 3
            if cell(pos, k) and not cell(pos, (k + 3) & 3): break
        else: raise SystemExit('outline')
        d = k; pos = (pos[0] + D[k][0], pos[1] + D[k][1])
        if pos == r[0]: return [(x - 1, y - 1) for x, y in r]
        r.append(pos)
def simple(p, e):
    def rdp(q):
        if len(q) < 3: return q
        A, B = np.array(q[0], float), np.array(q[-1], float); d = B - A; n = np.hypot(*d); v = np.array(q, float) - A; k = np.abs(d[0] * v[:, 1] - d[1] * v[:, 0]) / n if n else np.hypot(v[:, 0], v[:, 1]); i = int(k.argmax())
        return rdp(q[:i + 1])[:-1] + rdp(q[i:]) if k[i] > e else [q[0], q[-1]]
    far = max(range(len(p)), key=lambda i: (p[i][0] - p[0][0]) ** 2 + (p[i][1] - p[0][1]) ** 2); return rdp(p[:far + 1])[:-1] + rdp(p[far:] + [p[0]])[:-1]
def ears(p):
    c = lambda a, b, d: (b[0] - a[0]) * (d[1] - a[1]) - (d[0] - a[0]) * (b[1] - a[1]); i = list(range(len(p))); r = []
    while len(i) > 3:
        best = None
        for n in range(len(i)):
            q = (i[n - 1], i[n], i[(n + 1) % len(i)]); A, B, C = (p[k] for k in q); z = c(A, B, C)
            if z > 0 and not any(c(A, B, p[k]) >= 0 and c(B, C, p[k]) >= 0 and c(C, A, p[k]) >= 0 for k in i if k not in q and p[k] not in (A, B, C)):
                s = max(np.hypot(A[0] - B[0], A[1] - B[1]), np.hypot(C[0] - B[0], C[1] - B[1]), np.hypot(A[0] - C[0], A[1] - C[1]))
                if best is None or s < best[0]: best = (s, n, q)
        if best is None:
            n = min(range(len(i)), key=lambda n: abs(c(p[i[n - 1]], p[i[n]], p[i[(n + 1) % len(i)]]))); i.pop(n); continue
        r.append(best[2]); i.pop(best[1])
    return r + [tuple(i)]
flame = fill(op & ~black); wire = [q for q in parts(black & (np.arange(H)[:, None] < 245)) if q[:150].any()]; rgb = a[..., :3]
def smooth(seeds):          # as far as the colour changes only little by little: one of the flames
    r = np.zeros((H, W), bool); st = list(seeds)
    while st:
        y, x = st.pop()
        if r[y, x]: continue
        r[y, x] = True
        for v, u in ((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)):
            if 0 <= v < H and 0 <= u < W and op[v, u] and not black[v, u] and not r[v, u] and abs(rgb[v, u] - rgb[y, x]).max() < 3: st.append((v, u))
    return r
outer = smooth([(60, 300)]); 
k = np.array(Image.fromarray(((outer) * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(5))).astype(bool); yellow = parts(fill(flame & ~k))[0]
S = 236 / H; P = []; T = []; L = []
MID = [(279, 75), (274, 110), (283, 160), (325, 235), (365, 310), (380, 365), (400, 330), (427, 307), (427, 400), (415, 465), (385, 525), (345, 562), (218, 592), (150, 572), (100, 525), (68, 450), (60, 385), (70, 325), (95, 264), (107, 300), (130, 330), (132, 260), (165, 165), (215, 107)]      # the middle flame: its colours run into those of the others, so it is drawn by hand
from PIL import ImageDraw; o_ = Image.new('L', (W, H)); ImageDraw.Draw(o_).polygon(MID, fill=1); orange = np.array(o_).astype(bool)
def piece(m, e):
    p = simple(outline(m), e); q = [(round((x - W / 2) * S), round((y - H / 2) * S)) for x, y in p]; q = [v for n, v in enumerate(q) if v != q[n - 1]]; t = ears(q); L.append((len(P), len(q), len(T), len(t))); P.extend(q); T.extend(t)
chip = parts(black)[0]
for m, e in ((flame, 5), (orange, 6), (yellow, 7), (chip, 5)): piece(m, e)
for m in wire: piece(m, 3)
print('flame3d', L, len(P), len(T))
open('b/flame3d.h', 'w').write('static const s8 FP[][2] = { %s };\nstatic const u8 FT[][3] = { %s };\nstatic const struct { u8 p, n, t, m; } FL[] = { %s };\n' % tuple(', '.join('{ %s }' % ', '.join(map(str, v)) for v in q) for q in (P, T, L)))
from PIL import ImageDraw
im = Image.new('RGB', (W, H)); d = ImageDraw.Draw(im)
for (p, n, t, m), c in zip(L, ['#c02010', '#f08020', '#ffd020', '#202020'] + ['#fff'] * 9):
    for v in T[t:t + m]: d.polygon([(P[p + k][0] / S + W / 2, P[p + k][1] / S + H / 2) for k in v], fill=c, outline='#000')
im.save('b/flame3d.png')
