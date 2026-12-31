/* SPDX-License-Identifier: GPL-3.0-or-later
   RetroBench3D's scene: a logo, a train and two ships, seen by a camera that flies for 28 seconds. How far it is depends on the clock, not on the
   number of pictures, so every Amiga gets the same film. Included by main.c. x is right, y up, z away; the painter's algorithm, farthest first. */
#include "b/models.h"
#define ABS(a) ((a) < 0 ? -(a) : (a))
struct vx { s16 x, y, z, w, u, v; };            /* as the camera sees it; w: height above the sea */
static s16 cm[9], cpos[3];  static u8 vcode[256];
#define vb ((struct vx *)(big + sizeof big - 256 * sizeof(struct vx)))        /* behind the picture of 64000 bytes: a 1 MB Amiga has no room to spare */
static u32 root(u32 n) { u32 r = 0, b = 1UL << 30; while (b > n) b >>= 2; for (; b; b >>= 2) if (n >= r + b) n -= r + b, r = (r >> 1) + b; else r >>= 1; return r; }
static void unit(s32 *v) { int i; u32 l; while (ABS(v[0]) > 16000 || ABS(v[1]) > 16000 || ABS(v[2]) > 16000) for (i = 0; i < 3; i++) v[i] >>= 1; l = root(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (!l) l = 1; for (i = 0; i < 3; i++) v[i] = (v[i] << 14) / (s32)l; }
static void lookat(const s16 *p, const s16 *t) {
    s32 f[3], r[3], u[3]; int i; for (i = 0; i < 3; i++) f[i] = (t[i] - p[i]) * 8, cpos[i] = p[i]; unit(f); r[0] = f[2]; r[1] = 0; r[2] = -f[0]; unit(r);
    u[0] = (f[1] * r[2] - f[2] * r[1]) >> 14; u[1] = (f[2] * r[0] - f[0] * r[2]) >> 14; u[2] = (f[0] * r[1] - f[1] * r[0]) >> 14; for (i = 0; i < 3; i++) cm[i] = r[i], cm[3 + i] = u[i], cm[6 + i] = f[i];
}
static void tocam(const s16 *m, s16 x, s16 y, s16 z, s16 *o) { o[0] = (x * m[0] + y * m[1] + z * m[2]) >> 14; o[1] = (x * m[3] + y * m[4] + z * m[5]) >> 14; o[2] = (x * m[6] + y * m[7] + z * m[8]) >> 14; }
#define NEAR 24
static s16 off(const struct vx *a, int p) { return p == 0 ? a->z - NEAR : p == 1 ? (a->z * 5 >> 3) + a->x : p == 2 ? (a->z * 5 >> 3) - a->x : p == 3 ? (a->z * 25 >> 6) + a->y : p == 4 ? (a->z * 25 >> 6) - a->y : a->w; }
static u8 code(const struct vx *a, int sea) { int i, c = 0; for (i = 0; i < 5 + sea; i++) if (off(a, i) < 0) c |= 1 << i; return c; }
/* cuts off what is out of the picture or under water, and draws the rest */
static void draw(struct vx *p, int n, int cut, int col, int sub) {
    struct vx b[2][16]; struct vx *o; s16 s[16][4]; int i, k, w = 0; s32 area = 0;
    for (k = 0; k < 6; k++) if (cut >> k & 1) { int m = 0; o = b[w]; w ^= 1; for (i = 0; i < n; i++) { struct vx *A = p + i, *B = p + (i + 1 == n ? 0 : i + 1); s16 da = off(A, k), db = off(B, k); if (da >= 0) o[m++] = *A; if ((da < 0) != (db < 0) && m < 15) { s32 t = ((s32)da << 12) / (da - db); int q; for (q = 0; q < 6; q++) ((s16 *)(o + m))[q] = ((s16 *)A)[q] + (((s32)(((s16 *)B)[q] - ((s16 *)A)[q]) * t) >> 12); m++; } } p = o; n = m; if (n < 3) return; }
    for (i = 0; i < n; i++) { s16 z = p[i].z < NEAR ? NEAR : p[i].z, x = 160 + ((s32)p[i].x << 8) / z, y = 100 - ((s32)p[i].y << 8) / z; s[i][0] = x < 0 ? 0 : x > 320 ? 320 : x; s[i][1] = y < 0 ? 0 : y > 200 ? 200 : y; s[i][2] = p[i].u << 8; s[i][3] = p[i].v << 8; }
    for (i = 0; i < n; i++) { k = i + 1 == n ? 0 : i + 1; area += (s32)s[i][0] * s[k][1] - (s32)s[k][0] * s[i][1]; } if (area <= 0) return;
    cpu->poly(big, s[0], n, col, sub, col == 255 ? texture : 0);
}
static void object(int o, const s16 *pos, const s16 *rot, int sea) {    /* rot: nine numbers, or none */
    s16 m[9], t[3], d[16]; u8 ord[16]; int i, k, n = OBJS[o][1], first = OBJS[o][0]; const s16 *w = rot;
    if (rot) for (i = 0; i < 3; i++) for (k = 0; k < 3; k++) m[i * 3 + k] = (cm[i * 3] * rot[k] + cm[i * 3 + 1] * rot[3 + k] + cm[i * 3 + 2] * rot[6 + k]) >> 14; else for (i = 0; i < 9; i++) m[i] = cm[i];
    tocam(cm, pos[0] - cpos[0], pos[1] - cpos[1], pos[2] - cpos[2], t); if (n > 16) n = 16;
    for (i = 0; i < n; i++) { const struct part3 *p = PARTS + first + i; s16 c[3]; tocam(m, p->c[0], p->c[1], p->c[2], c); d[i] = ((s32)(c[0] + t[0]) * (c[0] + t[0]) + (s32)(c[1] + t[1]) * (c[1] + t[1]) + (s32)(c[2] + t[2]) * (c[2] + t[2])) >> 12 & 0x7fff; for (k = i; k > 0 && (PARTS[first + ord[k - 1]].layer > p->layer || (PARTS[first + ord[k - 1]].layer == p->layer && d[ord[k - 1]] < d[i])); k--) ord[k] = ord[k - 1]; ord[k] = i; }
    for (i = 0; i < n; i++) {
        const struct part3 *p = PARTS + first + ord[i]; const s16 *v = VERTS[p->v]; const struct face *f = FACES + p->f; int all = 255, j; s16 fz[64]; u8 fo[64];
        for (k = 0; k < p->nv; k++, v += 3) { struct vx *q = vb + k; tocam(m, v[0], v[1], v[2], &q->x); q->x += t[0]; q->y += t[1]; q->z += t[2]; q->w = sea ? pos[1] + (w ? (v[0] * w[3] + v[1] * w[4] + v[2] * w[5]) >> 14 : v[1]) : 0; all &= vcode[k] = code(q, sea); }
        if (all) continue;
        for (k = 0; k < p->nf && k < 64; k++) { s16 z = p->sort ? (vb[f[k].i[0]].z >> 1) + (vb[f[k].i[2]].z >> 1) : 0; j = k; if (p->sort) for (; j > 0 && fz[fo[j - 1]] < z; j--) fo[j] = fo[j - 1]; fo[j] = k; fz[k] = z; }
        for (k = 0; k < p->nf && k < 64; k++) { const struct face *g = f + fo[k]; struct vx q[8]; int a = 255, r = 0; for (j = 0; j < g->n; j++) { a &= vcode[g->i[j]]; r |= vcode[g->i[j]]; } if (a) continue; for (j = 0; j < g->n; j++) { q[j] = vb[g->i[j]]; if (j < 4) q[j].u = g->uv[j * 2], q[j].v = g->uv[j * 2 + 1]; } draw(q, g->n, r, g->col, g->sub); }
    }
}
static void ground(s16 x0, s16 x1, s16 z0, s16 z1, s16 y, int col, int u, int v) {      /* a flat piece, seen from above */
    s16 c[4][2] = { { x0, z0 }, { x0, z1 }, { x1, z1 }, { x1, z0 } }; struct vx q[4]; int i, a = 255, r = 0, k; for (i = 0; i < 4; i++) { tocam(cm, c[i][0] - cpos[0], y - cpos[1], c[i][1] - cpos[2], &q[i].x); q[i].w = 0; q[i].u = u + (i > 1 ? 31 : 0); q[i].v = v + (i == 1 || i == 2 ? 0 : 31); k = code(q + i, 0); a &= k; r |= k; } if (!a) draw(q, 4, r, col, 0);
}
static void puff(const s16 *p, int r, int col) { struct vx q[8]; s16 c[3]; int i, a = 255, o = 0, k; tocam(cm, p[0] - cpos[0], p[1] - cpos[1], p[2] - cpos[2], c); if (c[2] < 330) return; for (i = 0; i < 8; i++) { q[i].x = c[0] - (r * COS(i * 128 + 64) >> 15); q[i].y = c[1] + (r * SN(i * 128 + 64) >> 15); q[i].z = c[2]; q[i].w = 0; k = code(q + i, 0); a &= k; o |= k; } if (!a) draw(q, 8, o, col, 0); }
static void turned(s16 *m, int yaw, int pitch, int roll) {      /* roll about x, then pitch about z (the bow goes down), then yaw about y */
    s32 cy = COS(yaw) >> 1, sy = SN(yaw) >> 1, cp = COS(pitch) >> 1, sp = SN(pitch) >> 1, cr = COS(roll) >> 1, sr = SN(roll) >> 1, a = sp * cr >> 14, b = sp * sr >> 14;
    m[0] = cy * cp >> 14; m[1] = (cy * a + sy * sr) >> 14; m[2] = (sy * cr - cy * b) >> 14; m[3] = -sp; m[4] = cp * cr >> 14; m[5] = -(cp * sr >> 14); m[6] = -(sy * cp >> 14); m[7] = (cy * sr - sy * a) >> 14; m[8] = (cy * cr + sy * b) >> 14;
}
/* where the camera is and what it looks at, every 4 seconds */
static const s16 WAY[9][6] = { { -1100, 330, -900, -100, 150, 0 }, { -620, 210, -720, 0, 170, 0 }, { 60, 170, -780, 0, 190, 0 }, { 700, 150, -560, 150, 90, -200 }, { 860, 330, 260, 100, 70, 1400 }, { 60, 230, 760, -30, 60, 1500 }, { -950, 280, 950, 0, 50, 1500 }, { -1500, 560, -500, 0, 100, 500 }, { -1500, 560, -500, 0, 100, 500 } };
#define FILM 28
static void sea(int t) {       /* sky and sea, line by line */
    int y, h = 100 + ((s32)cm[7] * 256 / (cm[4] ? cm[4] : 1)); u32 *p = (u32 *)big;
    for (y = 0; y < 200; y++) { u32 c; int i; if (y < h) { c = 31 - ((h - y) >> 2); if ((int)c < 0) c = 0; } else { int d = (s32)cpos[1] * 256 / (y - h + 1), s = 9 + ((y - h) >> 4) + (SN(d * 3 + t * 40) >> 13) + (SN(d * 7 - t * 24) >> 13); if (y - h < 3) s = 16; c = 32 + (s < 3 ? 3 : s > 28 ? 28 : s); } c |= c << 8; c |= c << 16; for (i = 0; i < 10; i++) { *p++ = c; *p++ = c; *p++ = c; *p++ = c; *p++ = c; *p++ = c; *p++ = c; *p++ = c; } }
}
static void film(u32 ms) {
    static const s16 tree[][2] = { { -900, 180 }, { -760, 330 }, { -640, 120 }, { 640, 200 }, { 780, 90 }, { 930, 300 }, { -1200, -420 }, { 1250, -480 }, { -1050, -640 }, { 1150, 220 } };
    s16 cam[6], pos[3], rot[9]; struct { s16 p[3], z; u8 o, kind, r; } it[40]; u8 ord[40]; int i, k, n = 0, s = ms >> 12, f = ms & 4095, t = ms >> 4; s16 train, sink;
    { const s16 *a = WAY[s ? s - 1 : 0], *b = WAY[s], *c = WAY[s + 1], *d = WAY[s + 2 > 8 ? 8 : s + 2]; s32 q = f >> 2; for (i = 0; i < 6; i++) { s32 e = 2 * a[i] - 5 * b[i] + 4 * c[i] - d[i], g = 3 * (b[i] - c[i]) + d[i] - a[i]; cam[i] = b[i] + ((((((g * q >> 10) + e) * q >> 10) + c[i] - a[i]) * q) >> 11); } } lookat(cam, cam + 3); sea(t);
    { static const s16 sun[3] = { 900, 330, 7000 }; puff(sun, 620, 7 * 32 + 22); puff(sun, 520, 7 * 32 + 28); }
    for (i = 0; i < 40; i++) ground(-2400 + (i & 7) * 600, -1800 + (i & 7) * 600, -1700 + (i >> 3) * 460, -1240 + (i >> 3) * 460, 0, 255, 0, 64);
    for (i = 0; i < 12; i++) ground(-2400 + i * 400, -2000 + i * 400, -262, -178, 1, 255, 96, 96); for (i = 0; i < 48; i++) ground(-2390 + i * 100, -2366 + i * 100, -256, -184, 2, 5 * 32 + 12, 0, 0); for (i = 0; i < 24; i++) for (k = 0; k < 2; k++) ground(-2400 + i * 200, -2200 + i * 200, -246 + k * 50, -240 + k * 50, 6, 4 * 32 + 24, 0, 0);
    train = -880 + (s32)(ms * 110 >> 10); sink = ms >> 7;        /* 0 to 223 */
#define ADD(X, Y, Z, O, K, R) (it[n].p[0] = X, it[n].p[1] = Y, it[n].p[2] = Z, it[n].o = O, it[n].kind = K, it[n].r = R, n++)
    ADD(0, 0, 0, O_LOGO, 0, 0); ADD(train, 6, -220, O_LOCO, 0, 0); ADD(train - 160, 6, -220, O_TENDER, 0, 0); for (i = 0; i < 3; i++) ADD(train - 324 - i * 216, 6, -220, O_COACH, 0, 0); for (i = 0; i < 10; i++) ADD(tree[i][0], 0, tree[i][1], O_TREE, 0, 0);
    ADD(60, 26 - (sink >> 1), 1500, O_LINER, 1, 0); ADD(-90, 12 + (SN(t * 3) >> 13), 1130, O_FREIGHTER, 2, 0);
    for (i = 0; i < 7; i++) { int a = (ms / 6 + i * 146) & 1023; ADD(train + 74 - (a >> 2) + (i & 1) * 8, 128 + (a >> 3), -221, 4 * 32 + 26 - (a >> 7), 3, 10 + (a >> 5)); }        /* steam */
    for (i = 0; i < 8; i++) { int a = (ms / 8 + i * 128) & 1023; ADD(-10 + (a >> 3) + (i & 1) * 20, 120 + (a >> 2), 1424, a < 200 ? 7 * 32 + 26 - (a >> 4) : a < 330 ? 3 * 32 + 22 : 4 * 32 + 9 - (a >> 8), 3, 22 + (a >> 5)); }        /* fire and smoke, where she was hit */
    for (i = 0; i < n; i++) { s16 c[3]; tocam(cm, it[i].p[0] - cpos[0], it[i].p[1] - cpos[1], it[i].p[2] - cpos[2], c); it[i].z = root((s32)c[0] * c[0] + (s32)c[1] * c[1] + (s32)c[2] * c[2]); for (k = i; k > 0 && it[ord[k - 1]].z < it[i].z; k--) ord[k] = ord[k - 1]; ord[k] = i; }
    for (i = 0; i < n; i++) { k = ord[i]; for (s = 0; s < 3; s++) pos[s] = it[k].p[s];
        if (it[k].kind == 3) puff(pos, it[k].r, it[k].o); else if (it[k].kind == 1) { turned(rot, 0, 6 + (sink >> 1), 4 + (sink >> 2)); object(O_LINER, pos, rot, 1); } else if (it[k].kind == 2) { turned(rot, -200, SN(t * 2) >> 13, SN(t * 3) >> 12); object(O_FREIGHTER, pos, rot, 1); } else object(it[k].o, pos, 0, 0); }
}
static void paint(void) {      /* the textures: 128 x 128, eight ramps of 32 shades */
    int x, y; u32 r = 12345; for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) { int c = 0, u = x & 31, v = y & 31, n; r = r * 1103515245 + 12345; n = r >> 28 & 3;
        if (y < 64) { if (y < LOGO3D_H && LOGO3D[y * 16 + (x >> 3)] >> (7 - (x & 7)) & 1) c = (y & 3) == 3 ? 4 * 32 + 25 - (y >> 4) : 4 * 32 + 31 - (y >> 3) - (n >> 1); }
        else if (y < 96) switch (x >> 5) { case 0: c = 2 * 32 + 14 + n * 2 + (SN(u * 32 + (SN(v * 32) >> 6)) >> 13); break; case 1: c = v < 3 ? 7 * 32 + 22 : v > 5 && v < 17 && (u & 15) > 2 && (u & 15) < 13 ? 7 * 32 + 29 - (v >> 2) : v == 19 ? 7 * 32 + 24 : 3 * 32 + 17 + (n >> 1); break;
            case 2: c = v < 3 ? 4 * 32 + 30 : v > 23 ? 3 * 32 + 16 : (v == 7 || v == 8 || v == 13 || v == 14) && (u & 7) > 2 && (u & 7) < 5 ? 7 * 32 + 30 : 4 * 32 + 9 + (n >> 1); break; default: c = (v & 7) == 0 || ((u + (v & 8)) & 15) == 0 ? 4 * 32 + 14 : 3 * 32 + 11 + n + (v >> 3 & 1) * 2; }
        else switch (x >> 5) { case 0: c = v > 6 && v < 14 && (u & 7) > 1 && (u & 7) < 6 ? 6 * 32 + 12 : v > 20 && v < 27 && (u & 7) > 1 && (u & 7) < 6 ? 7 * 32 + 28 : 4 * 32 + 28 + (n >> 1); break; case 1: c = (u & 15) == 0 || (v & 15) == 0 ? 2 * 32 + 9 : ((u & 15) == 3 && (v & 15) == 3) ? 7 * 32 + 26 : 2 * 32 + 15 + (n >> 1); break;
            case 2: c = u < 2 || u > 29 || v < 2 || v > 29 ? 5 * 32 + 10 : (u & 3) == 0 ? 6 * 32 + 11 : 6 * 32 + 19 + (n >> 1); break; default: c = 5 * 32 + 9 + n * 3; } texture[y * 128 + x] = c; }
}
static void scenecolours(void) { static const u32 key[8][3] = { { 0x0a0a38, 0x7a2c78, 0xffa860 }, { 0x04102c, 0x1c5890, 0xa8dcf0 }, { 0x06200c, 0x2c7c2c, 0xb0e060 }, { 0x280408, 0xb81c20, 0xff9080 }, { 0x101018, 0x7c808c, 0xffffff }, { 0x1c0e06, 0x7c4c24, 0xe0b884 }, { 0x060c34, 0x2060c0, 0x90d0ff }, { 0x401400, 0xe07c10, 0xfff4a0 } }; int i, n = depth > 5 ? 32 : 4; for (i = 0; i < 8 * n; i++) { int k = i % n * 512 / (n - 1), a = k >> 8; if (a > 1) a = 1; colour(i, mixc(key[i / n][a], key[i / n][a + 1], k - a * 256)); } }
static void t_scene(void) {
    u32 t, n = 0, d; u8 *p; section("3D: THE RETRO32 SCENE"); centre(29, "ONE MOMENT"); paint(); p = chunkyscreen(); scenecolours(); clearline(29); go(); t = now();
    while ((d = now() - t) < SECS(FILM)) { film(d / (E / 1000) * 1024 / 1000); showbytes(p); n++; } d = now() - t; fps3d[4] = per(n, d, 100); result("3D scene", fps3d[4], 2, "fps"); done();
}
