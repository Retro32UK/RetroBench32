/* SPDX-License-Identifier: GPL-3.0-or-later
   What demos are made of: a tunnel, fire, blitter lines and copper chunky. Included by main.c. */
static void t_tunnel(void) {        /* a table says for every point where in the texture to look */
    static const u8 atn[65] = { 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 8, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 12, 12, 13, 13, 13, 13, 14, 14, 14, 14, 14, 14, 15, 15, 15, 15, 15, 16, 16, 16, 16 }; u32 t, n = 0; int x, y, i; u8 *p; u16 *lut = (u16 *)(bt->fast ? bt->fast : work + 72000), *l = lut;
    section("TUNNEL 320x200"); centre(29, "ONE MOMENT"); maketexture(); p = chunkyscreen(); if (!aga) for (i = 0; i < 16384; i++) texture[i] >>= 3;
    for (y = 99; y >= 0; y--) { int r = 0; u32 rr = 0; u16 *right = l + 160, *left = right; for (x = 0; x < 160; x++) { u32 d = (u32)(x * x + x) + (u32)(y * y + y) + 1; int a, v; while (rr + 2 * r + 1 <= d) rr += 2 * r + 1, r++;
            a = x > y ? atn[(u16)((y * 64 + 32) / (x + 1))] : 32 - atn[(u16)((x * 64 + 32) / (y + 1))]; v = (4000 / (r + 4) & 127) << 7; *right++ = v | (128 - a & 127); *--left = v | (64 + a); } l += 320; }
    clearline(29); go(); t = now(); do { u32 a = (now() - t) / (E >> 7); cpu->tunnel(big, lut, texture, (a * 96 & 0x3f80) + (a >> 3 & 127)); BUFFERED(cpu->c2p(big, p, 8000, depth, 64000)); n++; } while (now() - t < SECS(5)); result("Tunnel", per(n, now() - t, 100), 2, "fps"); done();
}
static void t_fire(void) {
    u32 t, n = 0; int i; u8 *p; u32 *seed = (u32 *)(big + 63360); section("FIRE 320x200"); for (i = 0; i < 65600 / 4; i++) ((u32 *)big)[i] = 0; p = chunkyscreen(); go(); t = now();
    do { u32 r = 0; int k = 0; for (i = 0; i < 400; i++) { if (!k--) r = rand32(), k = 11; seed[i] = r & 1 ? 0xffffffff : 0x20202020; r >>= 2; }
        cpu->fire(big); if (aga) BUFFERED(cpu->c2p(big, p, 8000, 8, 64000)); else { u32 *s = (u32 *)big, *d = (u32 *)(work + 72000); for (i = 16000; i; i--) *d++ = *s++ >> 3 & 0x1f1f1f1f; cpu->c2p(work + 72000, p, 8000, 5, 64000); } n++; } while (now() - t < SECS(5));
    result("Fire", per(n, now() - t, 100), 2, "fps"); done();
}
static void t_lines(void) {
    u32 t, n = 0, f = 0; int i, cur = 0; section("BLITTER LINES"); depth = 2; for (i = 0; i < 12000; i++) ((u32 *)work)[i] = 0; showplanes(work, 8000); screen(2, 0x2200, 0, 0, 0); colour(1, 0x40a0ff); colour(2, 0xff6090); colour(3, 0xffffff); colour(0, 0); solid = 1; go(); t = now();
    do { u8 *s = work + (cur = cur == 2 ? 0 : cur + 1) * 16000; bclear(s, 20, 400);
        for (i = 0; i < 128; i++) { int a = i * 16 + f * 3, b = a + 400 + (SN(f * 4) >> 9); if (i & 1) a = -a, b = -b; line(s + (i & 1) * 8000, 160 + ((s32)SN(a) * 98 >> 15), 100 + ((s32)COS(a) * 98 >> 15), 160 + ((s32)SN(b) * 98 >> 15), 100 + ((s32)COS(b) * 98 >> 15)); }
        n += 128; f++; bw(); sync(); showplanes(s, 8000); present(); } while (now() - t < SECS(5)); solid = 0; result("Blitter lines", per(n, now() - t, 1), 0, "/s"); done();
}
static u16 *plasmacop; static volatile u32 plasmanext;
static void plasmaflip(void) { plasmacop[1] = plasmanext >> 16; plasmacop[3] = plasmanext; }
static u16 *cells(u16 *c) { u16 *d = (u16 *)extra; int y, x; plasmacop = c; MOVE(0x84, (u32)d >> 16); MOVE(0x86, (u32)d); MOVE(0x8a, 0);
    c = d; lastwait = 300; for (y = 24; y < 220; y++) { if (y == 212) { *c++ = 0xffdf; *c++ = 0xfffe; } *c++ = ((44 + y) & 255) << 8 | 0x39; *c++ = 0xfffe; for (x = 0; x < 40; x++) MOVE(0x180, 0); } MOVE(0x180, 0); return c; }
static void t_plasma(void) {          /* every colour of 40 x 49 blocks written anew by the processor: "copper chunky" */
    static u16 pal[256]; u32 t, n = 0; int i, x, y; section("COPPER PLASMA 40x49"); for (i = 0; i < 256; i++) pal[i] = (8 + (SN(i * 4) >> 12) & 15) << 8 | (8 + (SN(i * 4 + 340) >> 12) & 15) << 4 | (8 + (SN(i * 4 + 680) >> 12) & 15);
    screen(0, 0, 0, cells, 0); for (i = 0; i < 40960 / 4; i++) ((u32 *)extra)[i + 10240] = ((u32 *)extra)[i]; plasmanext = (u32)extra; onframe = plasmaflip; go(); t = now();
    do { u8 *d = extra + (n & 1 ? 0 : 40960); u16 *c = (u16 *)d + 3; u8 row[40]; int a = n * 5, b = n * 7; for (x = 0; x < 40; x++) row[x] = (SN(x * 14 + a) >> 9) + (SN(x * 9 - b) >> 10);
        for (y = 0; y < 49; y++) { u8 q = (SN(y * 17 + b) >> 9) + (SN(y * 6 - a) >> 10); if (y == 47) c += 2; for (x = 0; x < 40; x++, c += 2) { u16 v = pal[(u8)(row[x] + q)]; c[0] = v; c[82] = v; c[164] = v; c[246] = v; } c += 82 * 3 + 2; }
        plasmanext = (u32)d; n++; } while (now() - t < SECS(5)); onframe = 0; result("Copper plasma", per(n, now() - t, 10), 1, "fps"); done();
}
