/* SPDX-License-Identifier: GPL-3.0-or-later
   The two tests that use rays.c. Included by main.c. */
static struct rays rays; static u8 rlut[16 * 192], rgam[256]; static s16 rsphere[256][3];
static void setball(int i, int x, int y, int z, int r, int shiny) { struct ball *b = &rays.ball[i]; b->c[0] = x; b->c[1] = y; b->c[2] = z; b->rr = (u32)r * r; b->inv = (1L << 20) / r; b->shiny = shiny; }
/* red, green and blue in 6 steps each, or 3, and 16 tables that spread what lies between over the points next to each other */
static void rgbcolours(void) {
    int n = depth > 5 ? 6 : 3, d, c, v, i; for (d = 0; d < 16; d++) for (c = 0; c < 3; c++) for (v = 0; v < 64; v++) { int l = (v * (n - 1) * 16 + d * 63 + 31) / (63 * 16); if (l > n - 1) l = n - 1; l *= c == 0 ? n * n : c == 1 ? n : 1; rlut[d * 192 + c * 64 + v] = n == 3 ? l << 3 : l; }
    for (i = 0; i < n * n * n; i++) colour(i, (u32)(i / (n * n) * 255 / (n - 1)) << 16 | (u32)(i / n % n * 255 / (n - 1)) << 8 | (u32)(i % n * 255 / (n - 1))); for (i = 0; i < 256; i++) rgam[i] = root((u32)i << 8); rays.lut = rlut; rays.gamma = rgam;
}
static u8 row;       /* a fast processor looks at the clock after every eighth row only: see timed() in main.c */
static u32 lost; static void showing(u8 *p) { u32 a = now(); showbytes(p); lost += now() - a; }        /* only the tracing is timed, not the way to the screen */
static void t_rays(void) {
    u32 t, n = 0, shown; int f, step, y; u8 *p; static const s16 sun[3] = { -8000, 12200, -7400 }; section("RAY TRACING 320x200"); p = chunkyscreen(); rgbcolours(); for (y = 0; y < 16000; y++) ((u32 *)big)[y] = 0; for (y = 0; y < 3; y++) rays.sun[y] = sun[y]; rays.eye[0] = 0; rays.eye[1] = 760; rays.eye[2] = -2700; rays.balls = 4; go(); t = shown = now(); lost = 0;
    for (f = 0;; f++) { int a = f * 40 + 60, b = a * 2, h = SN(f * 48 + 200) >> 6; if (h < 0) h = -h; rays.turn = f * 6; setball(0, 0, 560 + (h >> 2), 0, 540, 0); setball(1, COS(a) * 1050L >> 15, 330, SN(a) * 1050L >> 15, 320, 1); setball(2, COS(a + 341) * 1050L >> 15, 330, SN(a + 341) * 1050L >> 15, 320, 1); setball(3, COS(a + 683) * 1050L >> 15, 330, SN(a + 683) * 1050L >> 15, 320, 1); (void)b;
        for (step = 8; step; step >>= 1) { for (y = 0; y < 200; y += step) { n += cpu->rayline(big, &rays, y, step, step == 8); if (cpukind > 3 && ++row & 7) continue; { u32 h = now(); if (h - t - lost >= SECS(10)) goto end; if (h - shown > SECS(1)) { showing(p); shown = now(); } } } if (step == 1 || !f) { showing(p); shown = now(); } } }        /* coarse at first, then finer: something to see on every Amiga */
end: t = now() - t - lost; showbytes(p); raysps = per(n, t, 1); result("Ray tracing", raysps, 0, "rays/s"); done();
}
static void t_paths(void) {
    u32 t, n = 0, shown; int k, y; u8 *p; u16 *sum = (u16 *)(work + 136000); section("PATH TRACING"); p = chunkyscreen(); rgbcolours(); for (y = 0; y < 16000; y++) ((u32 *)big)[y] = 0; for (y = 0; y < 6000; y++) ((u32 *)sum)[y] = 0;
    for (k = 0; k < 256; k++) { s16 z = k * 128 - 16320; s32 r = root(268435456UL - (s32)z * z); rsphere[k][0] = r * (COS(k * 633) >> 1) >> 14; rsphere[k][1] = r * (SN(k * 633) >> 1) >> 14; rsphere[k][2] = z; } rays.sphere = (const s16 (*)[3])rsphere;
    rays.eye[0] = rays.eye[1] = 0; rays.eye[2] = -3300; rays.balls = 2; setball(0, -430, -1024 + 400, 300, 400, 1); setball(1, 440, -1024 + 330, -250, 330, 0); go(); t = shown = now(); lost = 0;
    for (k = -1; k < 65; k++) { int s = k == -1 ? 4 : k == 0 ? 2 : 1; for (y = 0; y < 50; y += s) { n += cpu->pathline(big, sum, &rays, y, k < 1 ? 1 : k, k == -1 ? 4 : k < 2 ? 8 + s : 1); if (cpukind > 3 && ++row & 7) continue; { u32 h = now(); if (h - t - lost >= SECS(10)) goto end; if (h - shown > SECS(1)) { showing(p); shown = now(); } } } showing(p); shown = now(); }
end: t = now() - t - lost; showbytes(p); pathsps = per(n, t, 1); result("Path tracing", pathsps, 0, "paths/s"); done();
}
