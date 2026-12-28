/* SPDX-License-Identifier: GPL-3.0-or-later
   TerribleFire's logo, solid, turning, and all of it on fire. Included by main.c. The logo is drawn into the picture that the fire feeds on: what burns is
   the logo itself. Not part of the RetroBench3D score, so that scores stay comparable with those of older versions. */
#include "b/flame3d.h"
static s16 bv[2][64][4];
static void sheet(int l, int z, int side, const s32 *m, int light) {       /* one flat piece of it at depth z, seen from either side */
    int i, n = FL[l].n; s16 (*o)[4] = bv[side]; const s8 (*p)[2] = FP + FL[l].p; const u8 (*t)[3] = FT + FL[l].t;
    for (i = 0; i < n; i++) { s16 x = p[i][0], y = p[i][1], X = (x * (s16)m[0] + z * (s16)m[1]) >> 8, Z = (z * (s16)m[0] - x * (s16)m[1]) >> 8, Y = (y * (s16)m[2] - Z * (s16)m[3]) >> 8, q; Z = (y * (s16)m[3] + Z * (s16)m[2]) >> 8;
        q = (s32)m[4] / (Z + 420); X = 160 + ((s32)X * q >> 8); Y = 102 + ((s32)Y * q * 7 >> 11); o[i][0] = X < 0 ? 0 : X > 319 ? 319 : X; o[i][1] = Y < 0 ? 0 : Y > 197 ? 197 : Y; o[i][2] = light; }
    for (i = 0; i < FL[l].m; i++) { cpu->tri(big, o[t[i][0]], o[t[i][1]], o[t[i][2]], 0, 0); cpu->tri(big, o[t[i][0]], o[t[i][2]], o[t[i][1]], 0, 0); }
}
static void walls(int l, int from, int to, int s, const s32 *m, int light) {          /* what joins two such pieces */
    int i, n = FL[l].n; sheet(l, from, 0, m, light); if (to == from) return; { const s16 k = FL[l].m; (void)k; } sheet(l, to, 1, m, light);
    for (i = 0; i < n; i++) { int j = i + 1 == n ? 0 : i + 1, c = light + (i & 1 ? 14 : 0); s16 *a = bv[0][i], *b = bv[0][j], *d = bv[1][i], *e = bv[1][j]; a[2] = b[2] = d[2] = e[2] = c; if (s > 0) cpu->tri(big, a, d, b, 0, 0), cpu->tri(big, b, d, e, 0, 0); else cpu->tri(big, a, b, d, 0, 0), cpu->tri(big, b, e, d, 0, 0); }
}
static void t_burn(void) {
    static s16 sp[72][4]; u32 t, n = 0, d; int i, k, x; u8 *p; u32 *seed = (u32 *)(big + 63360); section("3D: TERRIBLEFIRE, BURNING"); for (i = 0; i < 65600 / 4; i++) ((u32 *)big)[i] = 0; for (i = 0; i < 72; i++) sp[i][3] = 0; p = chunkyscreen();
    { static const u32 key[5] = { 0x000000, 0x8c0c04, 0xf04808, 0xffb020, 0xfffce0 }; k = depth > 5 ? 256 : 32; for (i = 0; i < k; i++) { x = i * (1024 / k); colour(i, mixc(key[x >> 8], key[(x >> 8) + 1], x & 255)); } }
    go(); t = now(); do { u32 r = 0; int ms, a, b, s, near; s32 m[5]; d = now() - t; ms = d / (E / 1000); a = ms * 2 / 5 + (ms >> 5) * (ms >> 5) / 40; b = SN(ms >> 2) >> 9; m[0] = COS(a) >> 7; m[1] = SN(a) >> 7; m[2] = COS(b) >> 7; m[3] = SN(b) >> 7; k = ms > 1500 ? 1500 : ms; m[4] = 20000L + 40L * k + (SN(ms >> 1) >> 3);
        for (i = 0, k = 0; i < 400; i++) { if (!k--) r = rand32(), k = 11; seed[i] = r & 1 ? 0xffffffff : 0x20202020; r >>= 2; }          /* the ground burns, too */
        cpu->fire(big); s = m[0] >= 0 ? 1 : -1; near = m[0] < 0 ? -m[0] : m[0];
        walls(3, 34 * s, 12 * s, s, m, 24); walls(0, 11 * s, -11 * s, s, m, 90 + (near >> 3)); sheet(1, -15 * s, 0, m, 165 + (near >> 4)); sheet(2, -19 * s, 0, m, 215 + (near >> 4));
        sheet(4, -20 * s, 0, m, 250); sheet(5, -20 * s, 0, m, 250); walls(3, -12 * s, -34 * s, s, m, 30); sheet(3, -34 * s, 1, m, 6);
        for (i = 0; i < 72; i++) { s16 *q = sp[i]; if (q[3] <= 0) { const s16 *w; r = rand32(); w = bv[1][(r & 31) % FL[3].n]; q[0] = w[0] + (r >> 5 & 63) - 32 << 6; q[1] = (w[1] - (r >> 11 & 31)) << 6; q[2] = (r >> 16 & 255) - 128; q[3] = 20 + (r >> 24 & 31); } q[0] += q[2]; q[1] -= 90 + (i << 1); q[3]--; { int X = q[0] >> 6, Y = q[1] >> 6; if (X > 1 && X < 317 && Y > 1 && Y < 196) { u8 *g = big + Y * 320 + X; g[0] = g[1] = g[320] = g[321] = 255; } else q[3] = 0; } }
        showbytes(p); n++; } while (d < SECS(10)); d = now() - t; burnfps = per(n, d, 100); result("3D TerribleFire", burnfps, 2, "fps"); done();
}
