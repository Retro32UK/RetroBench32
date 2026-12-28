#!/usr/bin/env python3
"""The instruments of the particle demo's music, made from nothing: free for any use. The notes are in lofi.c."""
import numpy as np, struct, os
rnd = np.random.default_rng(75); os.makedirs('b', exist_ok=True); hz = lambda n: 440 * 2 ** ((n - 69) / 12)
def low(x, f, R, n=2):          # gentle low pass
    a = 1 - np.exp(-2 * np.pi * f / R)
    for _ in range(n):
        y = 0.; o = np.empty_like(x)
        for i, v in enumerate(x): y += a * (v - y); o[i] = y
        x = o
    return x
def rhodes(notes, R, d):        # an electric piano: a sine bent by another, a short tine, all a little out of tune
    t = np.arange(int(R * d)) / R; o = np.zeros(len(t))
    for i, n in enumerate(notes):
        f = hz(n) * (1 + rnd.normal() * .0007); s = np.maximum(t - i * .009, 0); w = 2 * np.pi * f * (s + .00035 * np.sin(2 * np.pi * .8 * s))
        o += (np.sin(w + (.9 * np.exp(-s * 3.2) + .12) * np.sin(w)) * np.exp(-s * (.75 + n * .004)) + .10 * np.sin(w * 4.02) * np.exp(-s * 9)) * np.minimum(s * 220, 1) * (1.25 if i == 0 else .9)
    return low(o, 2300, R) * np.minimum(1, (d - t) * 5)
S = []
def add(name, x, R, note=0, loop=0, peak=.96):
    x = x / np.abs(x).max() * peak * 127; q = np.clip(np.floor(x + rnd.random(len(x)) * .9 + .05), -127, 127).astype(np.int8)
    if len(q) & 1: q = q[:-1]
    S.append((name, q, R, note, loop))
R = 8820; t = lambda d, R: np.arange(int(R * d)) / R
add('MIN', rhodes([50, 57, 60, 65, 67], R, 2.15), R, 50)                          # minor seventh with the fourth on top
add('MAJ', rhodes([50, 57, 61, 64, 66], R, 2.05), R, 50)                          # major seventh and ninth
C = 128; n = 15; x = np.arange(C * n) / C; p = np.exp(-x * .55)                   # the bass: 128 to a wave, the last wave goes round
b = np.sin(2 * np.pi * x) + (.34 + .5 * p) * np.sin(4 * np.pi * x) + (.13 + .35 * p) * np.sin(6 * np.pi * x) + .05 * np.sin(8 * np.pi * x); b = np.tanh(b * 1.15) * np.minimum(1, x * 5); b[-C:] = b[-C * 2:-C] * 0 + np.tanh((np.sin(2 * np.pi * x[:C]) + .34 * np.sin(4 * np.pi * x[:C]) + .13 * np.sin(6 * np.pi * x[:C]) + .05 * np.sin(8 * np.pi * x[:C])) * 1.15)
add('BASS', b, C * hz(33), 33, C)
R = 8820; x = t(.34, R); k = np.sin(2 * np.pi * (47 * x + 3.1 * (1 - np.exp(-x * 34)))) * np.exp(-x * 9.5); k += low(rnd.normal(size=len(x)), 1800, R) * np.exp(-x * 170) * .8; add('KICK', np.tanh(k * 1.8) * np.minimum(1, (.34 - x) * 30), R)
R = 13230; x = t(.26, R); s = low(rnd.normal(size=len(x)), 3600, R) * np.exp(-x * 19) * 1.5 + np.sin(2 * np.pi * (178 * x + .5 * (1 - np.exp(-x * 60)))) * np.exp(-x * 24) * .75; s += np.roll(low(rnd.normal(size=len(x)), 5000, R) * np.exp(-x * 60), 130) * .5; add('SNARE', np.tanh(s * 1.4) * np.minimum(1, (.26 - x) * 40), R)
R = 15000; x = t(.09, R); h = rnd.normal(size=len(x)); h = low(h - low(h, 3800, R), 5500, R, 1) * np.exp(-x * 52); add('HAT', h, R, peak=.8)
R = 8820; x = t(.95, R); f = hz(69); v = 2 * np.pi * f * x + .10 * np.sin(2 * np.pi * 4.6 * x) * np.minimum(1, x * 3)                                # the lead: something between a vibraphone and a flute
add('LEAD', (np.sin(v + .5 * np.exp(-x * 7) * np.sin(v)) + .16 * np.sin(2 * v) * np.exp(-x * 4)) * np.minimum(1, x * 90) * np.exp(-x * 2.1) * np.minimum(1, (.95 - x) * 6), R, 69)
R = 7350; x = t(.58, R); c = low(rnd.normal(size=len(x)), 700, R, 1) * .10                # a worn record
for i in range(19): j = rnd.integers(0, len(x) - 40); c[j:j + 40] += rnd.normal() * .55 * np.exp(-np.arange(40) / 2.2) * np.cos(np.arange(40) * 1.9)
m = 500; c[:m] = c[:m] * np.linspace(0, 1, m) + c[-m:] * np.linspace(1, 0, m); add('DUST', c[:-m], R, 0, len(c) - m, peak=.8)
at = 0; h = '/* made by lofi.py */\nenum { %s };\nstatic const struct { u16 at, len, loop, note; u32 rate; } INST[] = {\n' % ', '.join('L_' + s[0] for s in S); body = b''
for name, q, R, note, loop in S:
    loop &= ~1; h += '    { %d, %d, %d, %d, %d },\n' % (at, len(q), loop, note, round(R)); d = q.tobytes() + (q[-loop:][:1].tobytes() * 2 if loop else bytes(2)); body += d; at += len(d)
assert at < 65500, at; open('b/lofi.h', 'w').write(h + '};\n#define LOFISIZE %d\n' % at); body += bytes(-len(body) % 4); open('b/lofi.bin', 'wb').write(struct.pack('>I', len(body)) + body); print('music: %d bytes' % at)
