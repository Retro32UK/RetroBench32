#!/usr/bin/env python3
"""The benchmark's own music (MP3) and film (CDXL), made from nothing: free for any use."""
import numpy as np, subprocess, struct, colorsys, os
os.makedirs('b', exist_ok=True); R = 44100; rnd = np.random.default_rng(1)
# --- a short piece of music: 5.6 s that repeat, 44.1 kHz stereo, 128 kbit/s
B = R * 60 / 137 / 4; N = int(B * 48 + .5); L = np.zeros(N); Q = np.zeros(N)
def put(s, at, l=1., r=1.):
    i = (int(at * B) + np.arange(len(s))) % N; np.add.at(L, i, s * l); np.add.at(Q, i, s * r)
t = lambda d: np.arange(int(d * B)) / R
saw = lambda f, x, n=14: sum(np.sin(2 * np.pi * f * k * x) / k for k in range(1, n) if f * k < 16000)
hz = lambda n: 440 * 2 ** ((n - 69) / 12)
for b in range(12):
    x = t(3); put(np.sin(2 * np.pi * (45 * x + 14 * (1 - np.exp(-x * 28)) / 4)) * np.exp(-x * 9) * .75, b * 4)
    x = t(1.2); put(rnd.normal(size=len(x)) * np.exp(-x * 45) * .13, b * 4 + 2, .7, 1)
    if b % 2: x = t(2.4); put((rnd.normal(size=len(x)) * .28 + np.sin(2 * np.pi * 190 * x) * .3) * np.exp(-x * 16), b * 4)
roots = [45, 41, 48]
for s in range(48):
    n = roots[s // 16]; x = t(.95); put(saw(hz(n - 12 + 12 * (s % 4 == 3)), x) * np.exp(-x * 7) * .22, s)
    c = [0, 7, 12, 15 if n == 45 else 16, 19, 24, 19, 12][s % 8]; x = t(3); a = saw(hz(n + 24 + c - 12), x, 8) * np.exp(-x * 8) * .11
    p = .5 + .45 * np.sin(s * .7); put(a, s, 1 - p, p); put(a * .4, s + 3, p, 1 - p)
for i, (n, d) in enumerate([(76, 6), (74, 2), (72, 4), (69, 4), (72, 6), (77, 2), (76, 4), (72, 4), (79, 6), (76, 2), (74, 4), (71, 4)]):
    at = sum(d2 for _, d2 in [(76, 6), (74, 2), (72, 4), (69, 4), (72, 6), (77, 2), (76, 4), (72, 4), (79, 6), (76, 2), (74, 4), (71, 4)][:i]); x = t(d * .98)
    put(saw(hz(n), x + .0001 * np.sin(2 * np.pi * 5.5 * x), 9) * np.minimum(1, x * 60) * np.exp(-x * 1.4) * .15, at, .8, .8)
m = np.stack([L, Q], 1); m = np.tanh(m / np.abs(m).max() * 1.7) * .92
(m * 32767).astype('<i2').tofile('b/m.raw')
subprocess.check_call('ffmpeg -loglevel error -y -f s16le -ar 44100 -ac 2 -i b/m.raw -b:a 128k -write_xing 0 -id3v2_version 0 b/m.mp3', shell=True)
# --- a film: 160 x 96 in HAM6, 12.5 pictures a second, 9 of them in a ring, with 8 bit sound at 11025 Hz
W, H, F = 160, 96, 9; snd = np.clip((np.interp(np.arange(884 * F) * 4 % N, np.arange(N), m.mean(1))) * 120, -127, 127).astype(np.int8)
yy, xx = np.mgrid[0:H, 0:W]; film = b''; prev = 0
for f in range(F):
    a = 2 * np.pi * f / F; X, Y = (xx - 80) / 48, (yy - 48) / 48; r = np.hypot(X, Y) + 1e-6; an = np.arctan2(Y, X)
    d = 1 / r; k = ((np.floor(d * 2 + f / F * 2) + np.floor((an / np.pi + 1) * 6 + d * .5)) % 2); fog = np.clip(r * .85, 0, 1)[..., None]     # a tunnel, and a drop of molten metal that goes round in it
    im = (np.where(k[..., None] > 0, [1, .55, .12], [.12, .25, .8])) * fog
    bx, by = .75 * np.cos(a), .38 * np.sin(a); R2 = .42; e = ((X - bx) ** 2 + (Y - by) ** 2) / R2 ** 2; z = np.sqrt(np.clip(1 - e, 0, 1)); nx, ny = (X - bx) / R2, (Y - by) / R2
    dif = np.clip(nx * -.5 + ny * -.6 + z * .62, 0, 1); sp = dif ** 24
    ball = np.stack([.25 + .75 * dif, .1 + .62 * dif ** 1.3, .08 + .2 * dif ** 3], -1) * (.75 + .25 * np.sin(ny * 9 + nx * 5 + a * 3)[..., None]) + sp[..., None]; im = np.where((e < 1)[..., None], ball, im)
    q = np.clip(im * 15 + (np.array([[0, 2], [3, 1]])[yy % 2, xx % 2] / 4 - .375)[..., None], 0, 15).round().astype(int)
    pal = [(0, 0, 0), (15, 15, 15), (15, 2, 2), (8, 1, 1), (13, 8, 2), (8, 5, 1), (4, 2, 1), (2, 4, 12), (1, 2, 7), (1, 1, 4), (11, 11, 11), (7, 7, 7), (4, 4, 4), (15, 9, 2), (2, 3, 9), (6, 3, 1)]; P = np.array(pal)
    out = np.zeros((H, W), int)
    for y in range(H):
        c = np.zeros(3, int)
        for x in range(W):
            g = q[y, x]; cand = [(((P - g) ** 2).sum(1).min(), int(((P - g) ** 2).sum(1).argmin()))]; dd = (c - g) ** 2; s = dd.sum()
            for ch, code in ((2, 16), (0, 32), (1, 48)): cand.append((s - dd[ch], code + g[ch]))
            v = min(cand[:1] if x == 0 else cand)[1]; out[y, x] = v        # each line begins with a colour of its own: pictures can stand side by side
            if v < 16: c = P[v].copy()
            else: c[{1: 2, 2: 0, 3: 1}[v >> 4]] = v & 15
    planes = b''.join(np.packbits(out >> b & 1, axis=1).tobytes() for b in range(6)); body = struct.pack('>16H', *[r << 8 | g << 4 | b for r, g, b in pal]) + planes + snd[884 * f:884 * f + 884].tobytes()
    size = 32 + len(body); film += struct.pack('>BBIIHHHHBBHH8x', 1, 1, size, size, 0, f + 1, W, H, 0, 6, 32, 884) + body
open('b/film.cdxl', 'wb').write(film); # 32 colours for the same film in five planes
def ham(b):
    pl = np.unpackbits(np.frombuffer(b[64:64 + 11520], np.uint8)).reshape(6, H, W); v = sum(pl[k].astype(int) << k for k in range(6)); o = np.zeros((H, W, 3), int)
    for y in range(H):
        c = [0, 0, 0]
        for x in range(W):
            q = v[y, x]; c = list(pal[q]) if q < 16 else [c[0], c[1], q & 15] if q < 32 else [q & 15, c[1], c[2]] if q < 48 else [c[0], q & 15, c[2]]; o[y, x] = c
    return o
px = np.concatenate([ham(film[i * (len(film) // F):]).reshape(-1, 3) for i in range(F)]).astype(float); cen = np.array(pal + [tuple(px[i]) for i in rnd.integers(0, len(px), 16)], float)
for _ in range(25):
    n = ((px[::7, None] - cen[None]) ** 2).sum(2).argmin(1)
    for k in range(2, 32):
        if (n == k).any(): cen[k] = px[::7][n == k].mean(0)
pal32 = [int(r) << 8 | int(g) << 4 | int(b) for r, g, b in cen.round().clip(0, 15)]; pal32[0], pal32[1] = 0, 0xfff
s = [round(32767 * np.sin(2 * np.pi * i / 1024)) for i in range(1280)]
f8 = [l.split('{')[1].split('}')[0] for l in open('ext/font8x8_basic.h') if l.strip().startswith('{')]
font = [[int(f'{int(v, 16):08b}'[::-1], 2) for v in l.split(',') if v.strip()] for l in f8][32:128]
open('b/tab.h', 'w').write('static const unsigned short PAL32[32]={%s};\n' % ','.join(map(str, pal32)) + 'static const short SIN[1280]={%s};\nstatic const unsigned char FONT[96][8]={%s};\n' % (','.join(map(str, s)), ','.join('{%s}' % ','.join(map(str, r)) for r in font)))
