/* SPDX-License-Identifier: GPL-3.0-or-later
   Ray tracing and path tracing with whole numbers only, so that every Amiga does the same work. Included by cpu.c, compiled for both processors.
   Places are in units (a sphere is a few hundred wide), directions have 14 bits behind the point, light 0 to 255 is what the screen can show. */
#define DOT(a, b) ((s32)(a)[0] * (b)[0] + (s32)(a)[1] * (b)[1] + (s32)(a)[2] * (b)[2])
#define FAR 30000
static u32 iroot(u32 n) { u32 r = 0, b = 1UL << 30; while (b > n) b >>= 2; for (; b; b >>= 2) if (n >= r + b) n -= r + b, r = (r >> 1) + b; else r >>= 1; return r; }
static void norm(s16 *o, s32 x, s32 y, s32 z) { s32 l; while (x > 16000 || x < -16000 || y > 16000 || y < -16000 || z > 16000 || z < -16000) x >>= 1, y >>= 1, z >>= 1; l = iroot(x * x + y * y + z * z); if (!l) l = 1; o[0] = (x << 14) / l; o[1] = (y << 14) / l; o[2] = (z << 14) / l; }
/* how far to a sphere from o along d, or FAR */
static s16 ball(const s16 *o, const s16 *d, const struct ball *s) {
    s16 v[3]; s32 b, q; v[0] = s->c[0] - o[0]; v[1] = s->c[1] - o[1]; v[2] = s->c[2] - o[2]; b = DOT(v, d) >> 14; if (b <= 0) return FAR;
    q = b * b - DOT(v, v) + s->rr; if (q <= 0) return FAR; b -= iroot(q); return b > 6 && b < FAR ? b : FAR;
}
static void along(s16 *p, const s16 *o, const s16 *d, s16 t) { p[0] = o[0] + ((s32)d[0] * t >> 14); p[1] = o[1] + ((s32)d[1] * t >> 14); p[2] = o[2] + ((s32)d[2] * t >> 14); }
static void mirror(s16 *d, const s16 *n) { s32 k = DOT(d, n) >> 13; int i; for (i = 0; i < 3; i++) { s32 v = d[i] - (k * n[i] >> 14); d[i] = v > 16384 ? 16384 : v < -16384 ? -16384 : v; } }
/* the angle of (x, y), 256 to the turn */
static u8 angle(s16 x, s16 y) { static const u8 t[17] = { 0, 3, 5, 8, 10, 12, 15, 17, 19, 21, 23, 25, 26, 28, 29, 31, 32 }; s16 a = x < 0 ? -x : x, b = y < 0 ? -y : y; u8 r; if (!a && !b) return 0; r = a > b ? t[((s32)b << 4) / a] : 64 - t[((s32)a << 4) / b]; if (x < 0) r = 128 - r; return y < 0 ? -r : r; }
static void sky(const s16 *d, s16 *c) { s16 y = d[1] < 0 ? 0 : d[1] >> 6; c[0] = 236 - y * 3 / 4; c[1] = 190 - (y >> 1); c[2] = 200 + (y >> 3); if (c[0] < 40) c[0] = 40; if (c[1] < 70) c[1] = 70; }
/* one ray and all that come of it. Returns how many that were */
static int trace(const struct rays *R, s16 *o, s16 *d, s16 *rgb) {
    int k, i, n = 0; s16 keep = 256, c[3], p[3], q[3]; rgb[0] = rgb[1] = rgb[2] = 0;
    for (k = 0; k < 4; k++) {
        s16 t = FAR, u; int hit = -1, lit = 1; n++; for (i = 0; i < R->balls; i++) if ((u = ball(o, d, R->ball + i)) < t) t = u, hit = i;
        if (hit < 0) { s32 f = d[1] < -300 ? ((s32)-o[1] << 14) / d[1] : FAR; if (f >= 14000) { sky(d, c); for (i = 0; i < 3; i++) rgb[i] += c[i] * keep >> 8; return n; } t = f; }
        along(p, o, d, t);
        if (hit < 0) { s16 fog; p[1] = 0; q[0] = q[2] = 0; q[1] = 16384; k += (p[0] >> 9 ^ p[2] >> 9) & 1 ? 0 : 4; for (i = 0; i < R->balls; i++) if (ball(p, R->sun, R->ball + i) != FAR) lit = 0; n++; { s16 v = k > 3 ? 214 : 40; c[0] = v; c[1] = v; c[2] = k > 3 ? 206 : 88; } if (!lit) c[0] = c[0] * 3 >> 3, c[1] = c[1] * 3 >> 3, c[2] = c[2] >> 1;
            fog = t > 4000 ? (t - 4000) / 40 : 0; if (fog > 0) { s16 s[3]; sky(d, s); for (i = 0; i < 3; i++) c[i] += (s[i] - c[i]) * fog >> 8; } if (k > 3) { for (i = 0; i < 3; i++) rgb[i] += (s32)c[i] * keep >> 8; return n; } /* the dark tiles are polished */ for (i = 0; i < 3; i++) rgb[i] += ((s32)c[i] * keep >> 8) * 3 >> 2; keep >>= 2; }
        else { const struct ball *s = R->ball + hit; for (i = 0; i < 3; i++) { s32 v = (s32)(p[i] - s->c[i]) * s->inv >> 6; q[i] = v > 16384 ? 16384 : v < -16384 ? -16384 : v; }
            if (!s->shiny) { s32 l = DOT(q, R->sun) >> 14; s16 g; u8 a = angle(q[0], q[2]) + R->turn, e = angle(iroot((s32)q[0] * q[0] + (s32)q[2] * q[2]), q[1]); int red = ((a >> 4) ^ ((e + 64) >> 4)) & 1; if (l > 0) { n++; for (i = 0; i < R->balls; i++) if (i != hit && ball(p, R->sun, R->ball + i) != FAR) l = 0; } if (l < 0) l = 0; g = 70 + (l * 186 >> 14); c[0] = red ? 226 * g >> 8 : 246 * g >> 8; c[1] = red ? 26 * g >> 8 : 246 * g >> 8; c[2] = red ? 34 * g >> 8 : 250 * g >> 8;
                for (i = 0; i < 3; i++) rgb[i] += ((s32)c[i] * keep >> 8) * 7 >> 3; keep >>= 3; }
            else { s32 g; s16 m[3]; for (i = 0; i < 3; i++) m[i] = d[i]; mirror(m, q); g = DOT(m, R->sun) >> 14; if (g > 15900) for (i = 0; i < 3; i++) rgb[i] += (g - 15900) * keep >> 9; keep = keep * 7 >> 3; } }
        mirror(d, q); for (i = 0; i < 3; i++) o[i] = p[i] + (q[i] >> 11);
    }
    return n;
}
static u8 shade_(const u8 *lut, int x, int y, const s16 *c) { static const u8 bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; const u8 *l = lut + bayer[(y & 3) << 2 | (x & 3)] * 192; int r = c[0] >> 2, g = c[1] >> 2, b = c[2] >> 2; r = r < 0 ? 0 : r > 63 ? 63 : r; g = g < 0 ? 0 : g > 63 ? 63 : g; b = b < 0 ? 0 : b > 63 ? 63 : b; return l[r] + l[64 + g] + l[128 + b]; }
/* a square of n x n in one colour, as well as the palette can do it */
static void block(u8 *p, int x, int y, int n, const u8 *lut, const s16 *c) { int i, k; if (n < 4) { for (i = 0; i < n; i++, p += 320) for (k = 0; k < n; k++) p[k] = shade_(lut, x + k, y + i, c); return; }
    { u32 row[4]; for (i = 0; i < 4; i++) for (k = 0; k < 4; k++) ((u8 *)row)[i * 4 + k] = shade_(lut, k, i, c); for (i = 0; i < n && y + i < 200; i++, p += 320) for (k = 0; k < n >> 2; k++) ((u32 *)p)[k] = row[i & 3]; } }
/* a line of blocks, step x step; all but the first time the ones that are there already are left out. Returns the rays */
static u32 rayline(u8 *pic, const struct rays *R, int y, int step, int first) {
    u32 n = 0; int x, i, k; for (x = 0; x < 320; x += step) { s16 o[3], d[3], c[3]; u8 *p; if (!first && !(x & step) && !(y & step)) continue; o[0] = R->eye[0]; o[1] = R->eye[1]; o[2] = R->eye[2]; norm(d, (x - 160) * 32, (88 - y) * 32, 300 * 32); n += trace(R, o, d, c);
        p = pic + y * 320 + x; block(p, x, y, step, R->lut, c); } return n;
}
/* --- the box: a room with one red and one green wall, a lamp in the ceiling and two balls. Light that comes by way of other things, too */
#define ROOM 1024
#define LAMP 340
static u32 dice; static u16 roll(void) { dice = dice * 69069UL + 1; return dice >> 16; }
static int path(const struct rays *R, s16 *o, s16 *d, s16 *rgb) {
    static const s16 WALL[6][3] = { { 200, 40, 36 }, { 44, 172, 52 }, { 190, 186, 176 }, { 196, 192, 184 }, { 190, 186, 176 }, { 0, 0, 0 } };       /* left, right, floor, ceiling, back, behind the eye: none */
    s16 keep[3] = { 256, 256, 256 }, p[3], q[3]; const s16 *col; int k, i, n = 0, see = 1; rgb[0] = rgb[1] = rgb[2] = 0;
    for (k = 0; k < 4; k++) { s32 t = FAR; int hit = -1, side = 5; n++;
        for (i = 0; i < 3; i++) { s16 e = d[i]; s32 w; if (e < 40 && e > -40) continue; if (i == 2 && e < 0) continue; w = ((s32)((e < 0 ? -ROOM : ROOM) - o[i]) << 14) / e; if (w < t) t = w, side = i * 2 + (e > 0); }
        for (i = 0; i < 2; i++) { s16 u = ball(o, d, R->ball + i); if (u < t) t = u, hit = i; }
        if (hit < 0 && side == 5 && d[2] <= 40) return n; along(p, o, d, t);
        if (hit < 0) { q[0] = q[1] = q[2] = 0; q[side >> 1] = side & 1 ? -16384 : 16384; col = WALL[side == 5 ? 4 : side]; if (side == 3 && p[0] < LAMP && p[0] > -LAMP && p[2] < LAMP && p[2] > -LAMP) { if (see) for (i = 0; i < 3; i++) rgb[i] += keep[i] * (i == 2 ? 3 : 4); return n; } }
        else { const struct ball *s = R->ball + hit; static const s16 blue[3] = { 70, 120, 226 }; for (i = 0; i < 3; i++) { s32 v = (s32)(p[i] - s->c[i]) * s->inv >> 6; q[i] = v > 16384 ? 16384 : v < -16384 ? -16384 : v; } if (s->shiny) { mirror(d, q); for (i = 0; i < 3; i++) o[i] = p[i] + (q[i] >> 11), keep[i] = keep[i] * 15 >> 4; see = 1; continue; } col = blue; }
        see = 0; for (i = 0; i < 3; i++) keep[i] = (s32)keep[i] * col[i] >> 8, o[i] = p[i] + (q[i] >> 11);
        { s16 l[3]; s32 x = (s32)(((roll() & 1023) - 512) * LAMP >> 9) - o[0], y = ROOM - 8 - o[1], z = (s32)(((roll() & 1023) - 512) * LAMP >> 9) - o[2], dd = x * x + y * y + z * z, a; norm(l, x, y, z); a = DOT(l, q) >> 14;      /* straight to the lamp */
          if (a > 0 && y > 0) { s32 far = iroot(dd); n++; for (i = 0; i < 2; i++) if (ball(o, l, R->ball + i) < far) a = 0; if (a) { a = (a >> 4) * (l[1] >> 4) >> 10; a = a * 520 / ((dd >> 10) + 60); if (a > 1000) a = 1000; for (i = 0; i < 3; i++) rgb[i] += (s32)keep[i] * a >> 8; } } }
        if (k == 2) return n;
        { const s16 *r = R->sphere[roll() & 255]; norm(d, (s32)q[0] + r[0], (s32)q[1] + r[1], (s32)q[2] + r[2]); }      /* and on, anywhere: more often straight up */
    }
    return n;
}
/* one more path for every point of a line of 80 (or, the first time, for every step-th, leaving out those that are done), and how it looks now,
   4 x 4 on the screen for each. Returns the paths */
static u32 pathline(u8 *pic, u16 *sum, const struct rays *R, int y, int n, int step) {
    int x, i, k, m = 0, w = 4 * (step & 7); u16 *s = sum + y * 240; dice += (u32)y * 7919 + n * 104729UL; for (x = 0; x < 80; x += step & 7, s += 3 * (step & 7)) { if (step & 8 && !(x & step & 7) && !(y & step & 7)) continue; m++; { s16 o[3], d[3], c[3]; u8 *p = pic + y * 1280 + x * 4; o[0] = R->eye[0]; o[1] = R->eye[1]; o[2] = R->eye[2]; norm(d, (x - 40) * 256 + (roll() & 255), (25 - y) * 256 - (roll() & 255), 58 * 256); path(R, o, d, c);
        for (i = 0; i < 3; i++) { u16 v = s[i] += c[i] > 1000 ? 1000 : c[i] < 0 ? 0 : c[i]; v = (u16)(v / (u16)n); c[i] = R->gamma[v > 255 ? 255 : v]; } block(p, 0, y * 4, w, R->lut, c); } } return m;
}
