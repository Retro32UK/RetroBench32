/* SPDX-License-Identifier: GPL-3.0-or-later
   RetroBench3D: a ring of 400 triangles in three kinds of light, a flight over a landscape, and a score. Included by main.c. */
#define RINGS 20
#define SIDES 10
static s16 rpos[RINGS * SIDES][3], rnor[RINGS * SIDES][3], rout[RINGS * SIDES][4], rz[RINGS * SIDES]; static u8 rtri[RINGS * SIDES * 2][3]; static u32 mark3d, fps3d[5], raysps, pathsps, burnfps;
/* a picture of bytes to the planes. Without AGA a 68020 and better does just the same work, all eight planes, and the upper five are what is seen: so an A3000 and an
   A4000 with the same processor can be compared. A 68000 only makes the five */
static void showbytes(u8 *p) { if (aga || is020) BUFFERED(cpu->c2p(big, aga ? p : p - 24000, 8000, 8, 64000)); else { u32 *s = (u32 *)big, *d = (u32 *)(work + 72000); int i; for (i = 16000; i; i--) *d++ = *s++ >> 3 & 0x1f1f1f1f; cpu->c2p(work + 72000, p, 8000, 5, 64000); } }
static void ringmake(void) { int i, k; for (i = 0; i < RINGS; i++) for (k = 0; k < SIDES; k++) { int n = i * SIDES + k, a = i * 1024 / RINGS, b = k * 1024 / SIDES; s32 r = COS(b), z = SN(b), d = 68 + (30 * r >> 15);
        rpos[n][0] = d * COS(a) >> 15; rpos[n][1] = d * SN(a) >> 15; rpos[n][2] = 30 * z >> 15; rnor[n][0] = (r * COS(a) >> 15) * 120 >> 15; rnor[n][1] = (r * SN(a) >> 15) * 120 >> 15; rnor[n][2] = z * 120 >> 15;
        { int r2 = (i + 1) % RINGS * SIDES, s2 = (k + 1) % SIDES; u8 *t = rtri[n * 2]; t[0] = n; t[1] = i * SIDES + s2; t[2] = r2 + s2; t[3] = n; t[4] = r2 + s2; t[5] = r2 + k; } } }
static void ringdraw(u32 a, int kind) {
    static s16 head[64], next[RINGS * SIDES * 2]; int i, k, n, ca = COS(a) >> 7, sa = SN(a) >> 7, b = a * 3 >> 2, cb = COS(b) >> 7, sb = SN(b) >> 7; for (i = 0; i < 16000; i++) ((u32 *)big)[i] = 0; for (i = 0; i < 64; i++) head[i] = -1;
    for (n = 0; n < RINGS * SIDES; n++) { s16 *p = rpos[n], *q = rnor[n], *o = rout[n], x, y, z, t; x = ((s16)p[0] * (s16)ca - (s16)p[1] * (s16)sa) >> 8; y = ((s16)p[0] * (s16)sa + (s16)p[1] * (s16)ca) >> 8; t = y; y = ((s16)t * (s16)cb - (s16)p[2] * (s16)sb) >> 8; z = ((s16)t * (s16)sb + (s16)p[2] * (s16)cb) >> 8;
        { u16 w = 65535U / (u16)(z + 330); o[0] = 160 + ((s16)x * (s16)w * 3 >> 9); o[1] = 100 + ((s16)y * (s16)w * 5 >> 10); } rz[n] = z;
        x = ((s16)q[0] * (s16)ca - (s16)q[1] * (s16)sa) >> 8; y = ((s16)q[0] * (s16)sa + (s16)q[1] * (s16)ca) >> 8; t = y; y = ((s16)t * (s16)cb - (s16)q[2] * (s16)sb) >> 8; z = ((s16)t * (s16)sb + (s16)q[2] * (s16)cb) >> 8;
        if (kind == 2) { o[2] = 64 + (x >> 1); o[3] = 64 + (y >> 1); } else { t = 56 - (s16)z - (x >> 1) - (y >> 1); o[2] = t < 24 ? 24 : t > 250 ? 250 : t; o[3] = 0; } }
    for (n = 0; n < RINGS * SIDES * 2; n++) { const u8 *c = rtri[n]; k = rz[c[0]] + rz[c[1]] + rz[c[2]]; k = (s16)(k + 330) * (s16)25 >> 8; k = k < 0 ? 0 : k > 63 ? 63 : k; next[n] = head[k]; head[k] = n; }
    for (k = 63; k >= 0; k--) for (n = head[k]; n >= 0; n = next[n]) { const u8 *c = rtri[n]; cpu->tri(big, rout[c[0]], rout[c[1]], rout[c[2]], texture, kind); }
}
static void t_ring(int kind) {
    static const char *const head[3] = { "3D: FLAT SHADED", "3D: GOURAUD SHADED", "3D: ENVIRONMENT MAPPED" }, *const name[3] = { "3D flat shaded", "3D Gouraud", "3D environment map" }; u32 t, n = 0; u8 *p; int x, y; section(head[kind]); ringmake();
    if (kind == 2) for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) { int dx = x - 44, dy = y - 40, d = (dx * dx + dy * dy) >> 4, c = 190 - (d >> 1) + (SN((x + y) * 24 + (SN(y * 16) >> 8)) >> 10); if (d < 12) c = 255 - d * 3; texture[y * 128 + x] = c < 20 ? 20 : c > 255 ? 255 : c; }
    p = chunkyscreen(); go(); t = now(); do { ringdraw((now() - t) / (E >> 8) + 100, kind); showbytes(p); n++; } while (now() - t < SECS(5)); t = now() - t; fps3d[kind] = per(n, t, 100); result(name[kind], fps3d[kind], 2, "fps"); done();
}
static void t_flat(void) { t_ring(0); }
static void t_gouraud(void) { t_ring(1); }
static void t_envmap(void) { t_ring(2); }
static void t_land(void) {
    u32 t, n = 0; int x, y; u8 *p; section("3D: VOXEL LANDSCAPE"); centre(29, "ONE MOMENT"); 
    for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) { int h = 90 + (SN(x * 16 + (SN(y * 8) >> 8)) >> 10) + (SN(y * 24 + (SN(x * 16) >> 8)) >> 10) + (SN((x + y) * 40) >> 12) + (SN((x - y) * 72) >> 13); texture[y * 128 + x] = h < 62 ? 62 : h; }
    p = chunkyscreen(); clearline(29); go(); t = now(); do { u32 a = (now() - t) / (E >> 8); cpu->land(big, texture, a * 40, a * 24 + (SN(a) >> 3), SN(a + (a >> 1)) >> 8, BSIN); showbytes(p); n++; } while (now() - t < SECS(5)); t = now() - t; fps3d[3] = per(n, t, 100); result("3D landscape", fps3d[3], 2, "fps");
    if (fps3d[0] && fps3d[1] && fps3d[2] && fps3d[3] && fps3d[4]) { static const u16 ref[5] = REF3D; u32 sum = 0; for (x = 0; x < 5; x++) sum += (u32)ref[x] * 1000 / fps3d[x]; mark3d = 500000 / (sum ? sum : 1);
        if (mark3d > 10000) { for (sum = x = 0; x < 5; x++) sum += (u32)ref[x] * 1000000 / fps3d[x]; mark3d = 500000000 / (sum ? sum : 1); }      /* an Amiga that fast needs finer figures: whole thousandths took a quarter of it away or gave it */
         hold(hz); result("RETROBENCH3D SCORE", mark3d, 0, ""); }      /* 100: an A1200 as it was sold */
    done();
}
