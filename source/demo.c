/* SPDX-License-Identifier: GPL-3.0-or-later
   The demo: nothing but particles, as many as this Amiga can move. Included by main.c.
   A fast processor with the AGA chips draws light into a picture of bytes that glows on and is turned into planes;
   all others set dots with one plane for each of the last pictures. */
enum { S_BALL, S_RING, S_GALAXY, S_DNA, S_CUBE, S_WAVES, S_AMIGA, S_BOING, S_KNOT, S_RETRO, S_SPAG, S_DISK, S_NIVRIG, S_GAMES, S_ADDICT, S_BBS, S_FZN, S_TTE, S_CLAUDE, S_NET, S_247, S_TEAM, S_JMC, S_TF, S_BAY, S_BEAT, S_SUB, S_OUTRUN, S_WARP, S_FIRE, S_CHAOS };
#define DW 320
#define DH 256
static u32 pal[256], palfrom[256], palto[256]; static int palstep;
static const u32 KEYS[][5] = {       /* from the faintest glow to the brightest */
    { 0x000000, 0x0a1a60, 0x3060e0, 0x90d0ff, 0xffffff }, { 0x000000, 0x500a50, 0xe02070, 0xffa040, 0xfffbe0 }, { 0x000000, 0x063a40, 0x10a090, 0xa0f080, 0xfffff0 },
    { 0x000000, 0x601000, 0xe04000, 0xffc020, 0xffffe0 }, { 0x000000, 0x280a70, 0x9030e0, 0xff80c0, 0xffffff }, { 0x000000, 0x5a0a0a, 0xe02020, 0xff9080, 0xffffff }, { 0x000000, 0x0c2c50, 0x7050d0, 0xffa060, 0xfff4d0 },
    { 0x000000, 0x2464ff, 0xff8010, 0xff9420, 0xffb850 }, { 0x000000, 0x601800, 0xd06000, 0xff9020, 0xffe0a0 },        /* SPAG: what shines faintly is blue, what shines brightly orange */
    { 0x000000, 0x0058f0, 0x0090ff, 0x00d8ff, 0xb0ffff }, { 0x000000, 0x0078ff, 0x70c8ff, 0xe8f6ff, 0xffffff }, { 0x000000, 0xb88c18, 0xd81008, 0xf01810, 0xff6850 }, { 0x000000, 0x065018, 0x10b040, 0x70ff90, 0xf0fff0 },
    { 0x000000, 0x0a2a70, 0x10a0c0, 0x90ffd0, 0xffffff }, { 0x000000, 0x702c18, 0xd97757, 0xf4b898, 0xfff4ec }, { 0x000000, 0xa01008, 0xf03010, 0xffa018, 0xfffce0 } };        /* Nivrig, Nivrig Games, Amiga Addict, a green screen; ice, Claude */
static void wantpal(int k) {
    int i; for (i = 0; i < 256; i++) palfrom[i] = pal[i];
    for (i = 0; i < 256; i++) { int d = i < 10 ? 0 : (i - 10) * 1024 / 246; const u32 *q = KEYS[k]; palto[i] = d >= 1020 ? q[4] : mixc(q[d >> 8], q[(d >> 8) + 1], d & 255); } palstep = 0;
}
static void palfade(void) {        /* 32 pictures from one to the next */
    int i, b; if (palstep >= 32) return; palstep++; for (i = 0; i < 256; i++) pal[i] = palstep == 32 ? palto[i] : mixc(palfrom[i], palto[i], palstep * 8);
    for (b = 0; b < 8; b++) { volatile u16 *c = (volatile u16 *)0xdff180; const u32 *p = pal + b * 32;
        W16(0x106) = b << 13 | 0x0c00; for (i = 0; i < 32; i++) { u32 v = p[i]; c[i] = (v >> 12 & 0xf00) | (v >> 8 & 0xf0) | (v >> 4 & 15); }
        W16(0x106) = b << 13 | 0x0e00; for (i = 0; i < 32; i++) { u32 v = p[i]; c[i] = (v >> 8 & 0xf00) | (v >> 4 & 0xf0) | (v & 15); } }
    W16(0x106) = 0x0c00;
}
static void bare(int d, u16 con0, int wide) {        /* the whole picture, and nothing else in it */
    u16 *c = cop; int i; sync(); ptrs = 0; W16(0x96) = 0x0180; W16(0x180) = 0x001; depth = d;
    MOVE(0x8e, 0x2c81); MOVE(0x90, 0x2cc1); MOVE(0x92, con0 & 0x8000 && !wide ? 0x3c : 0x38); MOVE(0x94, con0 & 0x8000 ? (wide ? 0xc8 : 0xd4) : wide ? 0xa0 : 0xd0); MOVE(0x102, 0); MOVE(0x104, 0x24); MOVE(0x108, 0); MOVE(0x10a, 0); if (aga) { MOVE(0x1fc, wide ? 3 : 0); MOVE(0x106, 0x0c00); MOVE(0x10c, 0x11); }
    for (i = 0; i < 8; i++) { MOVE(0x120 + i * 4, (u32)(chip + 0x3f00) >> 16); MOVE(0x122 + i * 4, (u32)(chip + 0x3f00)); }
    ptrs = c + 1; for (i = 0; i < d; i++) { MOVE(0xe0 + i * 4, shown[i] >> 16); MOVE(0xe2 + i * 4, shown[i]); }
    MOVE(0x182, 0); MOVE(0x100, con0); *c++ = 0xffff; *c++ = 0xfffe;
    W32(0x80) = (u32)cop; { u32 f = frames; while (frames == f) ; } W16(0x88) = 0; W16(0x96) = 0x8180;
}
#include "b/logos.h"
#ifdef PARTDEMO
#define LOGOBYTES LOGOS
#else
#define LOGOBYTES asset(A_LOGOS)      /* with the data: the program is large enough */
#endif
static u8 logos[LOGOSIZE + 4];
static void unlogo(void) { static int had; u32 i, k; if (had) return; had = 1; cpu->unpack(LOGOBYTES, logos); for (i = 0; i < sizeof LINES / sizeof *LINES; i++) for (k = LINES[i].w; k < LINES[i].size; k++) logos[LINES[i].at + k] ^= logos[LINES[i].at + k - LINES[i].w]; }
static u32 which;
static void logo(const u8 *m, int w, int h, int unit, s32 *x, s32 *y) {        /* any place in it, w bytes wide */
    u32 r, k, at; int b, t = 60; do { r = rand32(); at = (r >> 7) % (u32)(h * w); b = r & 7; } while (!(m[at] << b & 128) && --t); r = rand32(); k = at % w * 8 + b;
    if (!t) { *x = *y = 0; return; } *x = ((s32)k - w * 4) * unit + (s32)((r & 255) * unit >> 8); *y = ((s32)(at / w) * 2 - h) * (unit >> 1) + (s32)((r >> 8 & 255) * unit >> 8);
}
static void letters(const char *s, int n, int ux, int uy, s32 *x, s32 *y) {
    u32 r; int c, u, v, k = 60; do { r = rand32(); c = (r & 0xfff) * (n * 8) >> 12; v = r >> 12 & 7; u = c & 7; } while (!(FONT[(u8)s[c >> 3] - 32][v] << u & 128) && --k);
    *x = (c - n * 4) * ux + (s32)((r >> 16 & 255) * ux >> 8); *y = (v - 4) * uy + (s32)((rand32() >> 9 & 255) * uy >> 8);
}
/* made of rectangles, 100 wide and high: four lots each; the last number is how many of 256 come this far down the list */
struct slab { u8 x0, y0, x1, y1, upto; };
static const struct slab DISK[4][9] = {
    { { 0, 0, 91, 2, 40 }, { 0, 2, 2, 98, 84 }, { 98, 9, 100, 98, 124 }, { 0, 98, 100, 100, 168 }, { 91, 1, 95, 4, 174 }, { 95, 4, 99, 9, 182 }, { 3, 3, 97, 97, 255 } },          /* the case */
    { { 28, 0, 62, 34, 180 }, { 74, 0, 80, 34, 220 }, { 62, 0, 74, 5, 238 }, { 62, 29, 74, 34, 255 } },                                                             /* the shutter */
    { { 12, 44, 88, 46, 28 }, { 12, 46, 14, 97, 48 }, { 86, 46, 88, 97, 68 }, { 14, 46, 86, 55, 150 }, { 18, 62, 82, 64, 178 }, { 18, 71, 82, 73, 206 }, { 18, 80, 82, 82, 234 }, { 18, 89, 60, 91, 255 } },       /* the label */
    { { 0, 0, 91, 2, 40 }, { 0, 2, 2, 98, 84 }, { 98, 9, 100, 98, 124 }, { 0, 98, 100, 100, 168 }, { 0, 0, 0, 0, 255 } } },         /* the back, with its hub */
    CAR[9] = { { 22, 40, 78, 44, 24 }, { 18, 44, 24, 56, 40 }, { 76, 44, 82, 56, 56 }, { 8, 56, 92, 62, 104 }, { 6, 62, 94, 65, 126 }, { 8, 66, 92, 76, 200 }, { 10, 76, 26, 90, 224 }, { 74, 76, 90, 90, 248 }, { 40, 30, 60, 40, 255 } },         /* from behind, with somebody in it */
    NIVRIG[4][9] = {
    { { 0, 0, 100, 13, 131 }, { 88, 13, 100, 100, 236 }, { 0, 13, 12, 22, 247 }, { 81, 87, 88, 100, 255 } }, { { 0, 0, 100, 13, 131 }, { 88, 13, 100, 100, 236 }, { 0, 13, 12, 22, 247 }, { 81, 87, 88, 100, 255 } },
    { { 0, 22, 80, 35, 132 }, { 68, 35, 80, 100, 231 }, { 0, 35, 12, 44, 244 }, { 61, 87, 68, 100, 255 } }, { { 0, 44, 61, 58, 93 }, { 0, 87, 61, 100, 180 }, { 0, 58, 12, 87, 218 }, { 49, 58, 61, 87, 255 } } };
static const struct slab *slab(const struct slab *q, u32 r, s32 *x, s32 *y) {        /* in hundredths of a unit of 100 */
    u32 a = rand32(); while ((r & 255) > q->upto) q++; *x = q->x0 * 64 + (s32)((a & 1023) * (q->x1 - q->x0) >> 4) - 3200; *y = q->y0 * 64 + (s32)((a >> 10 & 1023) * (q->y1 - q->y0) >> 4) - 3200; return q;
}
static int lotshift, shutter;       /* which lot a particle is of, and how far the disk is open */
#define SLIDE 4000
/* --- a drive by the sea. Of eight lots four are the road and what goes by, one each the palms, the sun, the car and the name.
   What goes by has its place in the world in tx, ty and tz; from there it is brought nearer with every picture */
static void speaker(struct part *p, int lot);
static int dashift; static u32 roadphase; static s16 near_[512], bend[128]; static int curve;
#define FAR 1968
static void road(struct part *p, int lot) {
    u32 r = rand32(); s32 x, y, z; int side = r & 1 ? 1 : -1, a;
    switch (lot) {
    case 0: case 1: x = side * (19000 + (s32)(r >> 1 & 2047)); y = 13000; do z = rand32() % FAR; while (z % 492 > 246); break;          /* the kerbs */
    case 2: x = (s32)(r >> 1 & 1023) - 512; y = 13000; do z = rand32() % FAR; while (z % 656 > 300); break;                         /* the line in the middle */
    case 3: x = side * (22500 + (s32)(r >> 1) % 10000); y = 13000; z = rand32() % FAR; break;                                       /* the sand */
    case 4: { int k = (r >> 1 & 0xff) % 3, h = r >> 12 & 1023; r = rand32(); z = k * 656; if ((r >> 1 & 15) < 5) { x = 26500 - (h * h >> 10); y = 13000 - h * 23; }
        else { a = (r >> 9 & 7) * 73; x = 25500 + (5200L * h / 1024 * COS(a + 512) >> 15); y = -10500 + (3000L * h / 1024 * SN(a + 512) >> 15) + (h * h >> 8); } x *= side; break; }          /* palms */
    case 5: { int k = 9; do { r = rand32(); a = r & 511; x = r >> 9 & 1023; z = rand32() & 1023; if (z > x) x = z; y = -(x * 7 * SN(a) >> 15); } while ((y > -3600 && (-y / 450 & 1)) && --k); p->tx = x * 7 * COS(a) >> 15; p->ty = y; p->tz = 0; return; }       /* the sun goes down in stripes */
    case 6: { slab(CAR, r, &x, &y); p->tx = x * 3 >> 1; p->ty = (y * 3 >> 1) + 10300; p->tz = -200; return; }
    default: logo(LOGO_O, 20, LOGO_O_H, 156, &x, &y); p->tx = x; p->ty = y - 14300; p->tz = 0; return; }
    p->tx = x; p->ty = y; p->tz = (z + FAR - roadphase) % FAR + 160;
}
static void drive(struct part *p, u32 n, int speed) {
    for (; n; n--, p++) { int z = p->tz - speed; if (z < 160) z += FAR; p->tz = z; p->z = 0; { s16 q = near_[z >> 3]; p->x = ((s16)p->tx * q >> 8) + bend[z >> 5]; p->y = (s16)p->ty * q >> 8; } }
}
/* --- the shapes the old ones do not have; i is any number up to 65535 */
static void shape3(struct part *p, int s) {
    u32 r = rand32(), i = r & 0xffff; s32 x, y, z; int a, b;
    switch (s) {
    case S_BOING: {         /* the ball: twice as many on the red fields */
        int k = 12; do { r = rand32(); a = r & 1023; b = (r >> 10) & 511; } while (((((a >> 6) + (b >> 6)) & 1) || SN(b) >> 7 < (s32)(r >> 20 & 255)) && k-- > 0);
        y = 11500L * COS(b) >> 15; x = 11500L * SN(b) >> 15; z = x * SN(a) >> 15; x = x * COS(a) >> 15; break; }
    case S_KNOT: { s32 q; a = i & 1023; b = (i >> 10) * 16; q = 7600 + (3300L * COS(a * 3) >> 15) + (900L * COS(b) >> 15); x = q * COS(a * 2) >> 15; y = q * SN(a * 2) >> 15; z = (4200L * SN(a * 3) >> 15) + (900L * SN(b) >> 15); break; }
    case S_RETRO: { logo(LOGO_R, 16, LOGO_R_H, 244, &x, &y); z = (s32)(rand32() % 1800) - 900; break; }
    case S_SPAG: { if (which & 192) logo(LOGO_S, 16, LOGO_S_H, 236, &x, &y), z = (s32)(rand32() % 1800) - 900; else logo(LOGO_A, 16, LOGO_A_H, 236, &x, &y), z = (s32)(rand32() % 1000) - 1500; break; }       /* every fourth lot of 64 is the A, a little in front */
    case S_DISK: { int lot = which >> lotshift & 3; const struct slab *q = slab(DISK[lot], r, &x, &y); r >>= 8; z = lot == 0 || lot == 3 ? (s32)(r % 1500) - 750 : -800;
        if (lot == 3 && !q->x1) { a = r & 1023; b = r >> 10 & 7; b = b < 5 ? 830 + b * 20 : 200 + (r >> 13 & 63); x = (s32)b * COS(a) >> 15; y = 130 + ((s32)b * SN(a) >> 15); z = 800; } x *= 4; y *= 4; if (lot == 1) x -= shutter; break; }
    case S_NIVRIG: { int lot = which >> lotshift & 3, k = 9; s32 d; static const u8 top[4] = { 0, 0, 22, 44 }, side[4] = { 100, 100, 80, 61 };
        do { slab(NIVRIG[lot], r, &x, &y); d = x + 3200; z = side[lot] * 64 - d; if (z < d) d = z; { s32 e = y + 3200 - top[lot] * 64, g = 3200 - y; if (g < e) e = g; d += e; } r = rand32(); } while (d < 320 && --k);        /* the corners are round */
        x *= 4; y *= 4; z = (lot == 3 ? -2600 : lot == 2 ? 0 : 2600) + (s32)(r >> 8 & 511) - 256; break; }
    case S_GAMES: { static const s32 k = 15; if (which >> lotshift & 3) logo(LOGO_N, 32, LOGO_N_H, 123, &x, &y); else { slab(NIVRIG[1 + r % 3], r >> 8, &x, &y); x = (x * k >> 5) - 14200; y = y * k >> 5; } z = (s32)(rand32() % 1000) - 500; break; }
    case S_ADDICT: { if (which >> lotshift & 3) { int top = (which >> lotshift & 3) == 1 ? LOGO_D_H * 5 / 9 : 0; logo(LOGO_D + top * 24, 24, LOGO_D_H - top, 164, &x, &y); y += top * 82; z = (s32)(rand32() % 900) - 1300; } else logo(LOGO_G, 15, LOGO_G_H, 169, &x, &y), x += 6350, y += 2750, z = 900; break; }
    case S_BBS: { int lot = which >> lotshift & 7; z = 0; if (lot & 2) { letters("bbs.retro32.com:1337", 20, 180, 340, &x, &y); y += 8600; break; }        /* half of them for the address: it is small */
        if (lot == 5) letters("BBS", 3, 700, 780, &x, &y), y += 2300; else logo(LOGO_R, 16, LOGO_R_H, 236, &x, &y), y -= 6800; z = (s32)(rand32() % 900) - 450; break; }
    case S_TTE: { letters("TTE", 3, 1240, 1750, &x, &y); z = (s32)(rand32() % 2600) - 1300; break; }
    case S_FZN: { letters("fZn", 3, 1240, 1750, &x, &y); z = (s32)(rand32() % 2600) - 1300; break; }
    case S_NET: { if (which >> lotshift & 3) logo(LOGO_T, 26, LOGO_T_H, 122, &x, &y), x += 2850, y += 760; else logo(LOGO_B, 6, LOGO_B_H, 98, &x, &y), x -= 13100; z = (s32)(rand32() % 1000) - 500; break; }
    case S_247: { if ((which >> lotshift & 3) > 1) logo(LOGO_C, 24, LOGO_C_H, 164, &x, &y), y -= 330, z = (s32)(r % 900) - 1100; else logo(LOGO_L, 15, LOGO_L_H, 164, &x, &y), x -= 15744 - 60 * 164, z = (s32)(r % 900); break; }
    case S_JMC: { logo(LOGO_J, 16, LOGO_J_H, 244, &x, &y); z = (s32)(rand32() % 2600) - 1300; break; }
    case S_TF: { int lot = which >> lotshift & 3; if (lot == 0) logo(LOGO_K, 12, LOGO_K_H, 224, &x, &y); else if (lot == 1) logo(LOGO_F, 12, LOGO_F_H, 224, &x, &y); else logo(LOGO_H, 12, LOGO_H_H, 224, &x, &y); z = lot ? (s32)(rand32() % 2200) - 1100 : (s32)(rand32() % 600) - 1500; break; }        /* the chip a little in front of the flame */
    case S_BAY: { logo(LOGO_Y, 24, LOGO_Y_H, 163, &x, &y); z = (s32)(rand32() % 1400) - 700; break; }
    case S_TEAM: { if (which >> lotshift & 1) letters("SPAG", 4, 800, 1000, &x, &y), y -= 5400; else letters("A TEAM", 6, 620, 1000, &x, &y), y += 4600; z = (s32)(r % 1600) - 800; break; }
    case S_CLAUDE: { static const u8 ray[12][2] = { { 2, 96 }, { 24, 100 }, { 43, 88 }, { 67, 100 }, { 88, 92 }, { 108, 98 }, { 130, 100 }, { 150, 86 }, { 171, 96 }, { 194, 100 }, { 214, 90 }, { 236, 97 } }; s32 d, q;
        if ((which >> lotshift & 3) == 3) { letters("Claude", 6, 400, 440, &x, &y); y += 10200; z = (s32)(r % 900) - 450; break; }
        b = (r & 0xfff) * 12 >> 12; d = r >> 12 & 1023; q = rand32() & 1023; if (q > d) d = q; a = ray[b][0] * 4; q = (s32)((rand32() & 1023) - 512) * (420 + (d >> 1)) >> 9; d = d * ray[b][1] * 21 >> 8; x = (d * COS(a) - q * SN(a)) >> 15; y = ((d * SN(a) + q * COS(a)) >> 15) - 2300; z = (s32)(r >> 13 & 1023) - 512; break; }
    case S_SUB: { { int lot = which >> dashift & 7; speaker(p, lot == 7 ? 1 : lot); } return; }
    case S_OUTRUN: { { int lot = which >> dashift & 15; road(p, lot == 5 ? 7 : lot & 7); }        /* the name has half of the sun's lots, too */ return; }
    case S_DNA: {           /* two strands about each other, and what holds them together */
        if (rand32() & 1) { s32 q; b = rand32(); y = (s32)(i >> 1) - 16384; a = (y * 3 >> 6) + (r >> 16 & 1) * 400; q = 6400 + (700L * COS(b) >> 15); x = q * COS(a) >> 15; z = q * SN(a) >> 15; y += 700L * SN(b) >> 15; }
        else { s32 q = i & 255, e; if (q > 118 && q < 138) q = 118; y = (s32)((i >> 8) % 22) * 1500 - 15750; a = y * 3 >> 6; e = a + 400; x = 6400L * COS(a) >> 15; z = 6400L * SN(a) >> 15; x += ((6400L * COS(e) >> 15) - x) * q >> 8; z += ((6400L * SN(e) >> 15) - z) * q >> 8; y += (s32)(rand32() & 255) - 128; }
        break; }
    default: place(p, i, 65536, s); return;
    }
    p->tx = x; p->ty = y; p->tz = z;
}
static u8 opt[5] = { 0, 1, 1, 0, 0 };           /* effect, change, music, pictures a second, counter */
/* --- music: a slow beat. A fast processor mixes it, else the sound chip plays it by itself */
#define LOFIRATES 8
#include "lofi.c"
#include "lofiout.h"
static u32 tunestart, tunewr; static int tunemix;
#define TRING 18432
static void tunefill(void) {
    s8 *b = (s8 *)extra; u32 period = (E * 5 + 11025) / 22050, rd = (now() - tunestart) * 5 / period; static s8 l[512] __attribute__((aligned(4))), r[512] __attribute__((aligned(4))); if (!tunemix) return;
    if (now() - tunestart > SECS(600)) { u32 at = tunewr % TRING; tunestart = now(); tunewr = at; hush(); audio(0, b, TRING, period, 64); audio(1, b + TRING, TRING, period, 64); W16(0x96) = 0x8203; return; }
    if (rd > tunewr) tunewr = (rd & ~511) + 1024;
    while (tunewr < rd + TRING - 1024) { u32 x = tunewr % TRING; int i; lofirun(l, r, 512, cpukind >= 4); for (i = 0; i < 128; i++) { ((u32 *)(b + x))[i] = ((u32 *)l)[i]; ((u32 *)(b + TRING + x))[i] = ((u32 *)r)[i]; } tunewr += 512; }
}
/* the sound chip: bass; drums; keys; keys, or the lead while it has something to say. In three pictures: off, on, and what comes after it */
static u32 heard(void) {          /* which sample is to be heard now */
    u32 period = (E * 5 + 11025) / 22050, all = lticks * 441 - lleft, rd; if (!tunemix) return lticks * 441; rd = (now() - tunestart) * 5 / period; return rd > tunewr ? all : all - (tunewr - rd);
}
static u32 pclock; static u8 pon, pnext, pwho[4]; static int pacc;
static void paula(void) {
    static const u8 LOUD[VOICES] = { 60, 44, 50, 40, 64, 64, 64, 64, 0 }; int c, i; u8 new = 0;
    for (c = 0; c < 4; c++) if (pnext >> c & 1) { int k = lwhat[pwho[c]], loop = INST[k].loop; volatile u16 *a = (volatile u16 *)(0xdff0a0 + c * 16); *(volatile u32 *)a = (u32)lofidata + INST[k].at + INST[k].len - loop; a[2] = loop ? loop >> 1 : 1; }
    pnext = pon; if (pon) W16(0x96) = 0x8000 | pon; pon = 0;
    pacc += 50; if (pacc < hz) return; pacc -= hz; for (i = 0; i < VOICES; i++) lhit[i] = 0; lofitick();
    if (lhit[V_BASS]) pwho[0] = V_BASS, new |= 1; if (lhit[V_SNARE]) pwho[1] = V_SNARE, new |= 2; else if (lhit[V_KICK]) pwho[1] = V_KICK, new |= 2; else if (lhit[V_HAT]) pwho[1] = V_HAT, new |= 2;
    for (i = V_KEYS; i <= V_KEYS2; i++) if (lhit[i]) pwho[2] = pwho[3] = i, new |= 12; if (lhit[V_LEAD]) pwho[3] = V_LEAD, new |= 8; else if (lhit[V_ECHO] && pwho[3] == V_LEAD && !lhit[V_KEYS] && !lhit[V_KEYS2]) pwho[3] = V_ECHO, new |= 8;
    if (new) W16(0x96) = new; pnext &= ~new; pon = new;
    for (c = 0; c < 4; c++) { struct voice *q = &lv[pwho[c]]; volatile u16 *a = (volatile u16 *)(0xdff0a0 + c * 16); int v = (q->vol >> 6) * LOUD[pwho[c]] >> 8, k = lwhat[pwho[c]];
        if (pwho[c] == V_KEYS || pwho[c] == V_KEYS2) { int w = sway(); v = v * (256 - lduck) >> 8; v = v * (96 + (c == 2 ? w : -w)) >> 6; }
        if (new >> c & 1) { *(volatile u32 *)a = (u32)lofidata + INST[k].at; a[2] = INST[k].len >> 1; a[3] = pclock / (q->step ? q->step : 1); } a[4] = v > 64 ? 64 : v; }
}
static void quiet(void) { pacc += 50; if (pacc >= hz) { pacc -= hz; lofitick(); } }       /* no music, but the particles still have the beat */
static void tune(void) {
    u32 i, period = (E * 5 + 11025) / 22050; tunemix = 0; lleft = 0; if (!opt[2] || bt->songsize < LOFISIZE + 8) { lofistart((s8 *)bt->song + 4, 22050); pacc = 0; onframe = quiet; return; } for (i = 0; i < 81920 / 4; i++) ((u32 *)extra)[i] = 0;
    if (bt->fast && (cpukind >= 4 || (cpukind == 3 && mhz >= 4000))) { lofistart((s8 *)bt->song + 4, 22050); lleft = lwarm[0] = lwarm[1] = lerr[0] = lerr[1] = 0; tunemix = 1; tunestart = now(); tunewr = 0; tunefill(); audio(0, (s8 *)extra, TRING, period, 64); audio(1, (s8 *)extra + TRING, TRING, period, 64); W16(0x96) = 0x8203; tunestart = now(); return; }
    for (i = 0; i < LOFISIZE + 3 >> 2; i++) ((u32 *)extra)[i] = ((u32 *)(bt->song + 4))[i]; lofistart((s8 *)extra, 22050); pclock = (E * 5 << 5) / 22050 << 9; pon = pnext = 0; pacc = 0; onframe = paula;
}
/* --- mouse, joystick and keys */
static int input(void) {            /* what has just been pressed */
    static u8 was, my; static s16 roll; static u32 since; static u8 first = 1; int is = 0, edge; u16 j = W16(0x0c); u8 y = W16(0x0a) >> 8; s8 dy = y - my; my = y; if (first) { first = 0; dy = 0; W16(0x34) = 0xff00; }
    if ((j >> 8 ^ j >> 9) & 1) is |= I_UP; if ((j ^ j >> 1) & 1) is |= I_DOWN; if (j & 0x200) is |= I_LEFT; if (j & 2) is |= I_RIGHT; if ((CIAA(0) & 0xc0) != 0xc0) is |= I_GO; if (!(W16(0x16) & 0x400)) is |= I_BACK;
    is |= ikeys; edge = is & ~was; { u8 h = khit; khit = 0; edge |= h & ~was; } if (edge & I_GO) since = frames; if ((CIAA(0) & 0xc0) != 0xc0 && since && frames - since > (u32)hz) { edge |= I_BACK; since = 0; } was = is;        /* one button is enough: held for a second it leads back */
    roll += dy; if (roll > 24) edge |= I_DOWN, roll = 0; if (roll < -24) edge |= I_UP, roll = 0; return edge;
}
static void released(void) { u32 f = frames; while ((CIAA(0) & 0xc0) != 0xc0 || !(W16(0x16) & 0x400) || (ikeys && frames - f < (u32)hz)) input(); ikeys = khit = 0; input(); }       /* a key let go while nobody listened is not held for ever */
struct sc { u8 shape, pal, glow; const char *name; };
static const struct sc LIGHT[] = { { S_GALAXY, 0, 0, "GALAXY" }, { S_BEAT, 4, 2, "DANCE TO THE BEAT" }, { S_SUB, 6, 2, "MIC'S PARTICLE EFFECTS" }, { S_DISK, 0, 2, "FLOPPY DISK" }, { S_DNA, 0, 2, "DNA HELIX" }, { S_NIVRIG, 9, 2, "NIVRIG" }, { S_GAMES, 10, 2, "NIVRIG GAMES" }, { S_BOING, 5, 2, "MENTAL BALL" }, { S_RETRO, 1, 2, "RETRO32 LOGO" }, { S_BBS, 12, 2, "RETRO32 BBS" }, { S_OUTRUN, 1, 2, "OUT RUN" }, { S_TF, 15, 2, "TERRIBLEFIRE" }, { S_FIRE, 6, 1, "FIREWORKS" }, { S_FZN, 13, 2, "fZn" }, { S_TTE, 1, 2, "TTE" }, { S_ADDICT, 11, 2, "AMIGA ADDICT" }, { S_AMIGA, 1, 2, "AMIGA" }, { S_CHAOS, 4, 0, "STRANGE ATTRACTOR" }, { S_SPAG, 7, 2, "SPAG AMIGA GROUP" }, { S_NET, 10, 2, "NETSUPPORT" }, { S_CLAUDE, 14, 2, "CLAUDE" }, { S_WARP, 0, 0, "STARS" }, { S_JMC, 0, 2, "JMC" }, { S_KNOT, 4, 0, "KNOT" }, { S_247, 10, 2, "247 CONNECT" }, { S_BAY, 12, 2, "DIGITAL RETRO BAY" }, { S_WAVES, 2, 0, "WAVES" }, { S_RING, 3, 1, "RING OF FIRE" }, { S_TEAM, 5, 2, "SPAG A TEAM" }, { S_BALL, 0, 0, "SPHERE" }, { S_CUBE, 3, 1, "BURNING CUBE" }, { 0 } },
    DOTS[] = { { S_GALAXY, 0, 0, "GALAXY" }, { S_BEAT, 2, 0, "DANCE TO THE BEAT" }, { S_SUB, 1, 0, "MIC'S PARTICLE EFFECTS" }, { S_DISK, 0, 0, "FLOPPY DISK" }, { S_DNA, 5, 0, "DNA HELIX" }, { S_NIVRIG, 0, 0, "NIVRIG" }, { S_GAMES, 0, 0, "NIVRIG GAMES" }, { S_BOING, 4, 0, "MENTAL BALL" }, { S_RETRO, 1, 0, "RETRO32 LOGO" }, { S_BBS, 3, 0, "RETRO32 BBS" }, { S_OUTRUN, 1, 0, "OUT RUN" }, { S_TF, 4, 0, "TERRIBLEFIRE" }, { S_FZN, 5, 0, "fZn" }, { S_TTE, 1, 0, "TTE" }, { S_AMIGA, 1, 0, "AMIGA" }, { S_ADDICT, 7, 0, "AMIGA ADDICT" }, { S_JMC, 5, 0, "JMC" }, { S_KNOT, 2, 0, "KNOT" }, { S_SPAG, 1, 0, "SPAG AMIGA GROUP" }, { S_NET, 0, 0, "NETSUPPORT" }, { S_CLAUDE, 4, 0, "CLAUDE" }, { S_RING, 3, 0, "RING" }, { S_247, 0, 0, "247 CONNECT" }, { S_BAY, 3, 0, "DIGITAL RETRO BAY" }, { S_WAVES, 5, 0, "WAVES" }, { S_TEAM, 7, 0, "SPAG A TEAM" }, { S_BALL, 0, 0, "SPHERE" }, { S_CUBE, 4, 0, "CUBE" }, { 0 } };
static u32 c2ptime;
static int canglow_(void);
static int canglow(void) { static int known; if (!known) known = canglow_() ? 1 : -1; return known > 0; }
static int canglow_(void) { u32 t; if (!aga || !is020 || bt->fastsize < 262144) return 0; t = now(); BUFFERED(cpu->c2p(bt->fast, work, DW * DH / 8, 8, DW * DH)); c2ptime = now() - t; return c2ptime < E * 6 / 100; }
static const u8 SECSOF[] = { 5, 10, 20, 30, 60, 0 };
static void optline(int i, int on, const struct sc *list) {
    static const char *const name[6] = { "EFFECT", "CHANGE", "MUSIC", "PICTURES", "SHOW INFO", "START THE SHOW" }; char l[40], *o; int y = 57 + i * 15; box(112, y - 3, 416, 14, on ? EDGE : PANEL); txt(136, y, name[i], on ? INK : i == 5 ? GOLD : SOFT); if (i == 5) return;
    if (i == 0) { if (opt[0]) put(l, list[opt[0] - 1].name); else put(l, "ALL, ONE AFTER THE OTHER"); } else if (i == 1) { if (SECSOF[opt[1]]) { o = put(l, "EVERY "); o = num(o, SECSOF[opt[1]], 0); put(o, " SECONDS"); } else put(l, "ONLY ON A CLICK"); } else if (i == 2) put(l, opt[2] ? "ON" : "OFF"); else if (i == 4) put(l, opt[4] == 0 ? "OFF" : opt[4] == 1 ? "FPS" : "NAME, PARTICLES AND FPS"); else put(l, opt[3] == 0 ? "AS SUITS THIS AMIGA" : opt[3] == 1 ? "50 A SECOND, SMOOTHEST" : "17 A SECOND, MOST PARTICLES");
    txt(264, y, l, on ? INK : GOLD);
}
static int options(int soon) {          /* soon: begins by itself after a while. 0: back */
    int i, at = 5, e, n = 0, go_ = -1; const struct sc *list; u32 t0; hush(); list = canglow() ? LIGHT : DOTS; while (list[n].name) n++; if (opt[0] > n) opt[0] = 0;
    header("PARTICLES");
    panel(80, 34, 480, 116, "THE SHOW"); for (i = 0; i < 6; i++) optline(i, i == at, list); panel(80, 156, 480, 80, "DURING THE SHOW");
    { static const char *const h[8] = { "Click, fire or SPACE", "next effect", "F", "name, particles and FPS", "Right button or ESC", "back", "Fire held for a second", "back" }; for (i = 0; i < 4; i++) { txt(136, 179 + i * 14, h[i * 2], INK); txt(344, 179 + i * 14, h[i * 2 + 1], SOFT); } } txt(80, 243, "UP, DOWN: CHOOSE", INK); right(560, 243, "CLICK, FIRE, LEFT, RIGHT: CHANGE", INK); pagelist(1); released(); t0 = frames;
    while (go_ < 0) {
        u32 f = frames; while (frames == f) ; e = input(); if (e) soon = 0; if (soon && frames - t0 > (u32)hz * 8) return 1;
        if (e & I_BACK) go_ = 0; i = at; if (e & I_UP) at = at ? at - 1 : 5; if (e & I_DOWN) at = at == 5 ? 0 : at + 1; if (i != at) { optline(i, 0, list); optline(at, 1, list); }
        if (at == 5) { if (e & I_GO) go_ = 1; } else if (e & (I_GO | I_LEFT | I_RIGHT)) { static const u8 max[5] = { 0, 6, 2, 3, 3 }; int m = at ? max[at] : n + 1; opt[at] = (opt[at] + (e & I_LEFT ? m - 1 : 1)) % m; optline(at, 1, list); }
    }
    released(); return go_;
}
/* what is going on: into every plane, so that it has the brightest colour */
static char infoline[2][40]; static u32 fpst, fpsn;
static void counting(u32 n, const char *name) { char *o = infoline[1]; u32 d = now() - fpst; fpsn++; if (d < E / 2) return; if (opt[4] == 2) { put(infoline[0], name); o = num(o, n, 0); o = put(o, " PARTICLES  "); } else infoline[0][0] = 0; o = num(o, (fpsn * 10 * (E / 100) + d / 200) / (d / 100), 1); put(o, " FPS"); fpst = now(); fpsn = 0; }
static void info(u8 *b, int planes) { int k, p, y; if (!opt[4]) return; bw(); for (k = 0; k < 2; k++) { const char *s = infoline[k]; u8 *d = b + (230 + k * 11) * 40 + 2; for (; *s; s++, d++) for (y = 0; y < 8; y++) for (p = 0; p < planes; p++) d[p * 10240 + y * 40] = FONT[(u8)*s - 32][y]; } }
#define GROUPS 10
/* --- the dance. Of every eight lots of particles four are the heart: it beats with the bass drum, swells with the bass and takes another shape with
   every chord; two are the ring, which the snare throws outwards and the hi-hat moves on; two are bubbles, one bursting at every note of the tune */
static int dasub;
static struct { u32 seen; int wave, kick, snare, bass, ring, to, bar, note, flash; } da; static const s16 (*dazoom)[512];
static s16 bubble[4][3];
static void dancepoint(struct part *p, u32 k) {
    int lot = k >> dashift, w = lot & 7; s32 x, y, z; u32 r;
    if (w < 4) { static const u8 kind[4] = { S_BALL, S_KNOT, S_CUBE, S_RING }; int q = kind[da.bar & 3]; shape3(p, q); if (q == S_CUBE || q == S_BALL) { p->tx = p->tx * 5 >> 3; p->ty = p->ty * 5 >> 3; p->tz = p->tz * 5 >> 3; } else { p->tx = p->tx * 3 >> 2; p->ty = p->ty * 3 >> 2; p->tz = p->tz * 3 >> 2; } return; }
    r = rand32(); if (w < 6) { int a = r & 1023; s32 q = 15600 + (r >> 10 & 1023); if (!(a & 32)) q += 900; p->tx = q * COS(a) >> 15; p->tz = q * SN(a) >> 15; p->ty = (s32)(r >> 20 & 511) - 256; return; }
    { int a = r & 1023, b = r >> 10 & 511; const s16 *c = bubble[lot >> 3 & 3]; s32 q = 2700L * SN(b) >> 15; x = q * COS(a) >> 15; y = 2700L * COS(b) >> 15; z = q * SN(a) >> 15; p->tx = c[0] + x; p->ty = c[1] + y; p->tz = c[2] + z; }
}
/* the loudspeaker: frame and screws, rubber, three lots of cone, the dome in the middle, the wave that goes out from it, its name */
static void speaker(struct part *p, int lot) {
    u32 r = rand32(); int a = r & 1023; s32 q, z = 0, v = r >> 10 & 1023, u = rand32() & 1023, far = u > v ? u : v;
    if (dashift == 4) {         /* few dots: rings of them, evenly spaced, or nobody would see what it is */
        static const s16 ring[7] = { 14800, 12000, 10000, 8000, 6000, 3400, 15400 }, deep[7] = { 0, -900, 600, 1700, 2700, 1300, 0 }; a = ((which >> 7 << 4 | (which & 15)) * 633 + lot * 90) & 1023;
        q = ring[lot]; p->tx = q * COS(a) >> 15; p->ty = q * SN(a) >> 15; p->tz = deep[lot]; return; }
    switch (lot) {
    case 0: q = 13900 + (v * 5 >> 2); if (r >> 20 & 1) { a = (r & 7) * 128 + 64 + (u & 15); q = 14300 + (v >> 1); z = -300; } break;
    case 1: q = 11600 + (1150L * COS(v) >> 15); z = -(1150L * SN(v & 511) >> 15); break;
    case 5: q = far * 37 >> 3; z = 1500 - (4700 - q) * (4700 + q) / 9000; break;
    case 6: q = 15200 + (v >> 1); break;
    default: q = far; if (r >> 21 & 1) q = (q | 127) - (u & 15); q = 4700 + q * 6; z = (11000 - q) * 5 >> 3; }          /* some of it in rings */
    p->tx = q * COS(a) >> 15; p->ty = q * SN(a) >> 15; p->tz = z;
}
static int dance(struct part *Q, u32 n, u32 ready, int tick, int lead) {          /* what has been played since the last picture; 1: a new chord */
    u32 t = heard() + lead * 441, all = lbeats, k; int i, chord = 0; if (all - da.seen > 60) da.seen = all;
    da.wave += tick * 9; while (tick--) { da.kick -= (da.kick >> 3) + (da.kick > 0); da.snare -= (da.snare >> 4) + (da.snare > 0); da.bass -= (da.bass >> 5) + (da.bass > 0); da.flash -= (da.flash >> 2) + (da.flash > 0); da.ring += (da.to - da.ring + 7) >> 3; }
    while (da.seen != all) { const struct beat b = lbeat[da.seen & 63]; if ((s32)(t - b.at) < 0) break; da.seen++;
        switch (b.voice) {
        case V_KICK: da.wave = 0; da.kick = b.vol; da.flash = b.vol; for (k = 0; k < ready; k++) { struct part *p; if (!(k & 3)) if (k >> dashift & 4) { k |= 3; continue; } if (k & 3) continue; p = &Q[k]; p->x += p->x >> 1; p->y += p->y >> 1; p->z += p->z >> 1; } break;      /* one in four is thrown out of it */
        case V_SNARE: da.snare = b.vol + 60 > 255 ? 255 : b.vol + 60; break;
        case V_HAT: da.to += 21; break;
        case V_BASS: da.bass = 160 + (45 - b.key) * 4; break;
        case V_KEYS: case V_KEYS2: if (b.vol > 120) { da.bar++; chord = 1; } break;
        case V_LEAD: if (!dasub) { s16 *c = bubble[i = da.note++ & 3]; int a = da.note * 211; c[0] = 13000L * COS(a) >> 15; c[2] = 13000L * SN(a) >> 15; c[1] = (74 - b.key) * 900;
            for (k = 0; k < ready; k++) { int lot = k >> dashift; if ((lot & 7) < 6 || (lot >> 3 & 3) != i) { k |= (1 << dashift) - 1; continue; } dancepoint(&Q[k], k); Q[k].x = c[0] + (rand32() & 511) - 256; Q[k].y = c[1] + (rand32() & 511) - 256; Q[k].z = c[2]; } break; }
        }
    }
    return chord;
}
static void demo(void) {
    int light = 0, sets = 1, scene = -1, i, shape = 0, tick = 1; u32 n, room, done_ = 0, t0 = 0, f = 0, last, spin = 0, budget, work_, way = 0, fix, t2; static u8 had[2][DW * DH / 32]; u8 *pic = 0; struct part *Q; s16 *recip = 0; int planes = aga ? 8 : 5, slot = 0, cur = 0;
    struct { s16 x, y; u16 age; u8 pal; } g[GROUPS]; s32 cy = 128, cx = 160; int gain = 120; u32 grown = 0;
    const struct sc *list; int scenes = 0, e; hush(); sync(); paged = 0; W16(0x96) = 0x0180; W16(0x180) = 0; for (i = 0; i < 512; i++) rec[i] = 65536L * 255 / (i - 256 + 620) / 64;
    unlogo(); light = canglow(); lotshift = light ? 6 : 0; pic = bt->fast; if (light) tick = c2ptime > E * 3 / 100 ? 4 : c2ptime > E * 11 / 1000 ? 2 : 1; list = light ? LIGHT : DOTS; while (list[scenes].name) scenes++; if (opt[0]) scene = opt[0] - 2;
    if (light) { for (i = 0; i < DW * DH / 4; i++) ((u32 *)pic)[i] = 0; recip = (s16 *)(pic + DW * DH + 640); for (i = 0; i < 1024; i++) recip[i] = i < 8 ? 0 : 65536L * 40 / (i * 4) / 4 > 32767 ? 32767 : 65536L * 40 / (i * 4) / 4; Q = (struct part *)(recip + 1024); room = (bt->fastsize < 614400 ? bt->fastsize : 614400) - 90000; }
    else { Q = (struct part *)big; room = sizeof big; if (bt->fastsize > room) Q = (struct part *)bt->fast, room = bt->fastsize < 614400 ? bt->fastsize : 614400; }
    room /= sizeof(struct part); n = light ? 1500 : is020 ? 250 : 120; for (i = 0; i < (int)room; i++) { u32 r = rand32(); Q[i].x = COS(r) >> 1; Q[i].y = SN(r >> 10) >> 1; Q[i].z = SN(r) >> 1; Q[i].tx = Q[i].ty = Q[i].tz = 0; }
    for (i = 0; i < WORKSIZE / 4; i++) ((u32 *)work)[i] = 0; for (i = 0; i < 256; i++) pal[i] = 0;
    if (!light) { depth = planes; for (i = 0; i < planes; i++) shown[i] = (u32)work + (i + 1) * 10240; bare(planes, planes == 8 ? 0x0211 : 0x5200, 0); tick = cpukind >= 4 && bt->fast ? 1 : cpukind >= 3 ? 2 : 3; }
    else { depth = 8; showplanes(work, 10240); bare(8, 0x0211, 1); }
    if (opt[3]) tick = opt[3] == 1 ? 1 : 3; tune(); e = 0; infoline[0][0] = infoline[1][0] = 0; fpst = now(); fpsn = 0; { int first = 1;
     budget = E / hz * tick; last = frames; fix = c2ptime; memset(had, 1, sizeof had);
    for (;;) {
        e = input(); if (e & I_BACK) break; if (e & I_FPS) { opt[4] = (opt[4] + 1) % 3; infoline[0][0] = infoline[1][0] = 0; }
        if (light) {        /* as an eye does it: open while it is dark, close when it glares */
            const u8 *q = pic + (f * 12 & 1020), *e = pic + DW * DH; u32 lit = 0, glare = 0; for (; q < e; q += 244) { int k; for (k = 0; k < 4; k++) if (q[k] > 14) { lit++; if (q[k] > 236) glare++; } }
            if (lit > 6) { if (glare * 100 > lit * 9) gain -= (gain >> 4) + 1; else if (glare * 100 < lit * 5) gain += (gain >> 6) + 1; } if (gain > 700) gain = 700; if (gain < 6) gain = 6; }
        const struct sc *sc; u32 t;
        if (first || e & I_GO || (SECSOF[opt[1]] && !opt[0] && now() - t0 > SECS(SECSOF[opt[1]]))) { first = 0; scene = scene + 1 >= scenes ? 0 : scene + 1; t0 = now(); f = way = 0; grown = 0; done_ = 0; shape = list[scene].shape;
            dashift = light ? 6 : 4; if (shape == S_OUTRUN) { near_[0] = 256; for (i = 1; i < 512; i++) near_[i] = i < 20 ? 256 : 160 * 256 / (i * 8); }
            dasub = shape == S_SUB; if (shape == S_BEAT || dasub) { int j, k; da.seen = lbeats; if (tunemix) while (da.seen && (s32)(lbeat[(da.seen - 1) & 63].at - heard()) > 0) da.seen--; for (j = 0; j < 4; j++) if (!bubble[j][0]) bubble[j][0] = 13000L * COS(j * 256 + 128) >> 15, bubble[j][2] = 13000L * SN(j * 256 + 128) >> 15; dazoom = (const s16 (*)[512])(extra + 65536);
                if (!light) for (j = 0; j < 16; j++) for (k = 0; k < 512; k++) ((s16 *)(extra + 65536))[j * 512 + k] = (s32)rec[k] * (13 + j) >> 4; } if (light) wantpal(list[scene].pal); else ppal(list[scene].pal); for (i = 0; i < GROUPS; i++) g[i].age = 128 - i * 13; }
        if (shape == S_BAY && way && way % 128 < tick) { static const u8 hue[4] = { 12, 0, 4, 1 }, dot[4] = { 3, 0, 5, 1 }; i = way >> 7 & 3; if (light) wantpal(hue[i]); else ppal(dot[i]); }        /* through the colours of its letters */
        sc = &list[scene]; t = now(); if (light) palfade();
        sets = !light && ((shape >= S_RETRO && shape < S_BEAT) || shape == S_AMIGA) ? planes : 1; if (n * sets > room) n = room / sets;        /* few dots: another set of them in every picture that still glows */
        if (shape == S_BEAT) { static const u8 hue[4] = { 4, 0, 2, 1 }, dot[4] = { 2, 0, 3, 1 }; u32 k; if (done_ > n) done_ = n; if (dance(Q, n, done_, tick, light ? 2 : tick + 1)) { if (light) wantpal(hue[da.bar & 3]); else ppal(dot[da.bar & 3]); way = 0; done_ = 0; }
            k = n / (light ? 24 : 12) + 4; if (k > n - done_) k = n - done_; for (; k; k--, done_++) { u32 w = done_ >> dashift & 7; if (way && w >= 6 && f > 200) continue; dancepoint(&Q[done_], done_); } }
        else if (shape < S_WARP) { u32 k; if (dasub) dance(Q, n, done_, tick, light ? 2 : tick + 1); k = n / (light ? 24 : sets > 1 ? 12 : 40) + 4; u32 all = n * sets; if (done_ > all) done_ = all; if (k > all - done_) k = all - done_; for (; k; k--) { struct part *p = &Q[done_]; which = done_; shape3(p, shape); if (sets > 1) { int k = done_ >= n ? 6 : 3; p->x = p->tx + ((p->x - p->tx) >> k); p->y = p->ty + ((p->y - p->ty) >> k); p->z = p->tz; } done_++; } }          /* they set out for the next shape one after the other */
        else if (shape == S_WARP) { while (done_ < n) { u32 r = rand32(); Q[done_].tx = (s32)(r & 32767) - 16384; Q[done_].ty = (s32)(rand32() & 32767) - 16384; Q[done_].tz = r % 4000; done_++; if (!(done_ & 1023)) break; } }
        spin += tick * 4; cx = 160; cy = 128;
        { int tilt = (SN(spin / 3) >> 7) + 30, a = spin, zoom = 256 + (SN(spin / 2) * 70 >> 15); s16 turn[4];
          if (shape >= S_RETRO && shape < S_BEAT) { int w = way * 4; tilt = SN(w * 2 / 3) >> 10; a = w - (SN(w) * 125 >> 15); zoom = 318; cy = 128 + (SN(w) >> 12); if (shape == S_GAMES || shape == S_NET || shape == S_247) zoom = 340;
              if (shape == S_DISK && way % 300 < tick) { u32 k; s32 d = shutter ? -SLIDE : SLIDE; shutter += d; for (k = 0; k < done_; k++) if ((k >> lotshift & 3) == 1) Q[k].tx -= d; grown = f + 70; }
              if (shape == S_CLAUDE) zoom = 290; if (!light) a = SN(w) >> 9, tilt = SN(w * 2 / 3) >> 10; }          /* the shutter goes to and fro */       /* round and round, quickly where it is seen from behind */
          if (shape == S_AMIGA) { tilt = SN(spin / 2) >> 10; a = SN(spin) >> 9; zoom = 325 + (SN(way * 3) * 30 >> 15); }
          if (shape == S_BOING) { int ph = (way * 5) & 511; s32 b = SN(ph); static s32 whirl; u32 k; if (f == 0) whirl = 0;
            if (f && ph < tick * 5) { whirl = 60; for (k = 0; k < n; k++) { struct part *p = &Q[k]; u32 r = rand32(); s32 q = 200 + (r & 511) + (r & 0x7000 ? 0 : 500), x = p->x * q >> 8, y = p->y * q >> 8, z = p->z * q >> 8; p->x = x > 30000 ? 30000 : x < -30000 ? -30000 : x; p->y = y > 30000 ? 30000 : y < -30000 ? -30000 : y; p->z = z > 15000 ? 15000 : z < -15000 ? -15000 : z; } }        /* every time it hits the ground it goes to pieces */
            else if (!(f & 7)) { u32 at = rand32() % n, m = n / 12; for (k = at; k < n && k < at + m; k++) { struct part *p = &Q[k]; p->x = p->x * 3 >> 1; p->y = p->y * 3 >> 1; p->z = p->z * 5 >> 2; } }       /* and never sits still */
            spin += whirl >> 1; whirl -= (whirl >> 5) + (whirl > 0); tilt = 45 + (SN(f * 3) >> 9); a = spin; zoom = 225 + (SN(way * 23) * 18 >> 15); cy = 176 - (b * 90 >> 15); cx = 160 + (SN(way * 2) * 70 >> 15); }
          if (shape == S_DNA) { tilt = 60 + (SN(spin / 3) >> 9); a = spin / 2; zoom = 330; } if (shape == S_WAVES) tilt = 90; if (shape == S_KNOT) tilt = spin / 2;
          turn[0] = SN(a); turn[1] = COS(a); turn[2] = SN(tilt); turn[3] = COS(tilt);
          if (shape == S_OUTRUN) { u32 k; int speed = tick * 22; roadphase = (roadphase + speed) % FAR; curve = (SN(way) + SN(way * 5 / 3 + 300)) >> 8; for (i = 0; i < 128; i++) bend[i] = (s32)curve * i * i >> 8;
            for (k = 0; k < done_; k += 1 << dashift) if ((k >> dashift & 7) < 5) drive(Q + k, done_ - k < 1u << dashift ? done_ - k : 1 << dashift, speed); turn[0] = turn[2] = 0; turn[1] = turn[3] = 32767; }
          int heart = 200 + (da.kick * 5 >> 3) + (da.bass >> 2), wide = 236 + (da.snare * 3 >> 2); s16 turn2[4]; const s16 *zr = 0, *zh = 0;
          if (shape == S_BEAT) { tilt = 40 + (SN(spin / 3) >> 10); turn[2] = SN(tilt); turn[3] = COS(tilt); turn2[0] = SN(da.ring); turn2[1] = COS(da.ring); i = 60 + (SN(spin / 2) >> 9); turn2[2] = SN(i); turn2[3] = COS(i); if (!light) { i = (heart >> 4) - 13; zh = dazoom[i < 0 ? 0 : i > 15 ? 15 : i]; i = (wide >> 4) - 13; zr = dazoom[i < 0 ? 0 : i > 15 ? 15 : i]; } }
          int part_[8], text = 0;           /* how large each lot is drawn */
          if (dasub) { int push = (da.kick * 3 >> 2) + (da.bass >> 2); if (light && f & 1) push = -push >> 1; tilt = SN(way * 2) >> 10; a = SN(way * 3) >> 8; turn[0] = SN(a); turn[1] = COS(a); turn[2] = SN(tilt); turn[3] = COS(tilt); text = 1; part_[0] = 256 + (da.kick * (f & 1) >> 5); part_[1] = 256 + (push >> 3); part_[2] = part_[3] = part_[4] = 256 + (push >> 2); part_[5] = 256 + (push >> 1); part_[6] = da.wave > 190 ? 446 : 256 + da.wave; part_[7] = part_[1]; }
          if (light) {
            cpu->glow(pic, DW * DH, sc->glow, f); t2 = now() - t;
            if (shape == S_WARP) cpu->warp(Q, done_ < n ? done_ : n, pic, recip, 40 * tick, gain);
            else if (shape == S_CHAOS) {
                static const s16 K[6][4] = { { -140, 160, 100, 70 }, { 170, 170, 60, 120 }, { 150, -180, 160, 90 }, { -170, 130, -10, -121 }, { -140, 160, 100, 70 }, { 150, -180, 160, 90 } };       /* Clifford Pickover's attractor */
                static int next; int w = way; s16 v[4]; if (w % 220 < tick) next = (next + 1) % 6; for (i = 0; i < 4; i++) v[i] = K[next][i] + (SN(w * (2 + i) + i * 300) * 9 >> 15);        /* breathing about one set of numbers after the other */
                cpu->chaos(n * 3, pic, BSIN, v, 6 + (gain >> 2));
            } else if (shape == S_FIRE) {
                u32 each = n / GROUPS; for (i = 0; i < GROUPS; i++) { struct part *q = Q + each * i; u32 k;
                    if ((g[i].age += tick) > 130 + i) { g[i].age = 0; g[i].x = (s32)(rand32() % 30000) - 15000; g[i].y = -(s32)(rand32() % 13000) + 1000;
                        for (k = 0; k < each; k++) { u32 r = rand32(); int a = r & 1023, b = r >> 10 & 511; s32 sp = i & 1 ? 430 : (r >> 19 & 15) * 24 + 90, h = sp * SN(b) >> 15; q[k].x = g[i].x; q[k].y = g[i].y; q[k].z = 0; q[k].ty = sp * COS(b) >> 15; q[k].tx = h * COS(a) >> 15; q[k].tz = h * SN(a) >> 15; } }
                    cpu->fall(q, each, tick); turn[0] = 0; turn[1] = 32767; turn[2] = 0; turn[3] = 32767; k = g[i].age; cpu->splat(q, each, pic, rec, turn, 0, 256, 160, 128, k < 12 ? 150 : k < 118 ? 150 - k : 28, gain); }
            } else if (shape == S_OUTRUN) { static const u8 shine[8] = { 90, 90, 100, 40, 80, 90, 120, 110 }; u32 k; for (k = 0; k < done_; k += 64) { int w = k >> 6 & 7; cpu->splat(Q + k, done_ - k < 64 ? done_ - k : 64, pic, rec, turn, w > 4, 256, 160 + (w == 6 ? curve >> 4 : w == 5 && k & 512 ? (curve * 63 >> 8) * 105 / 256 : 0), 128 + (w == 6 && f & 4), shine[w], gain); }
            } else if (text) { static const u8 shine[8] = { 80, 60, 70, 70, 70, 110, 0, 60 }; u32 k; for (k = 0; k < done_; k += 64) { int w = k >> 6 & 7, l = shine[w]; if (w == 6) { l = 90 - (da.wave >> 1); if (l <= 0) continue; }
                cpu->splat(Q + k, done_ - k < 64 ? done_ - k : 64, pic, rec, turn, 1, part_[w] * 9 >> 3, 160, 128, l, gain + (w > 1 && w < 6 ? gain * da.flash >> 9 : 0)); }
            } else if (shape == S_BEAT) { u32 k; int bright = gain + (gain * da.flash >> 9); for (k = 0; k < n; k += 64) { int w = k >> 6 & 7; cpu->splat(Q + k, n - k < 64 ? n - k : 64, pic, rec, w >= 4 && w < 6 ? turn2 : turn, 1, w < 4 ? heart : w < 6 ? wide : 256, 160, 128, w < 4 ? 78 : 100, w < 4 ? bright : gain + (w < 6 ? gain * da.snare >> 8 : 0)); }
            } else if (shape >= S_SPAG && shape < S_BEAT) { static const u8 shine[][4] = { { 30, 110, 110, 110 }, { 45, 110, 110, 45 }, { 110, 110, 60, 28 }, { 28, 110, 110, 110 }, { 16, 75, 75, 75 }, { 150, 150, 65, 65 }, { 90, 90, 90, 90 }, { 90, 90, 90, 90 }, { 80, 80, 80, 90 }, { 45, 110, 110, 110 }, { 30, 30, 110, 110 }, { 90, 90, 90, 90 }, { 90, 90, 90, 90 }, { 150, 42, 95, 95 }, { 90, 90, 90, 90 } }; u32 k; for (k = 0; k < n; k += 64) cpu->splat(Q + k, n - k < 64 ? n - k : 64, pic, rec, turn, f < 150 || f < grown, zoom, cx, cy, shine[shape - S_SPAG][k >> 6 & 3], gain);
            } else cpu->splat(Q, n, pic, rec, turn, (f < 150 || f < grown || shape == S_BOING) | (shape == S_BOING ? 2 : 0), zoom, cx, cy, 78, gain);
            work_ = now() - t; sync(); t = now(); BUFFERED(cpu->c2pdark(pic, work + cur * 81920, 10240, DW * DH, had[cur])); t = now() - t; work_ += t; fix = (fix * 7 + t + t2) >> 3; if (opt[4]) { info(work + cur * 81920, 8); memset(had[cur] + 2300, 1, 200); } showplanes(work + cur * 81920, 10240); cur ^= 1;
          } else {
            u8 *d = work + slot * 10240; bclear(d, 20, 256); bw(); if (text) { u32 k; for (k = 0; k < done_; k += 16) { int w = k >> 4 & 7, q = (part_[w] * 9 >> 7) - 13; if (w == 6 && da.wave > 190) continue; particles256(Q + k, done_ - k < 16 ? done_ - k : 16, d, dazoom[q < 0 ? 0 : q > 15 ? 15 : q], turn, 2); } } else if (shape == S_OUTRUN) { u32 k; for (k = 0; k < done_; k += 16) particles256(Q + k, done_ - k < 16 ? done_ - k : 16, d, rec, turn, (k >> 4 & 7) > 4); } else if (shape == S_BEAT) { u32 k; for (k = 0; k < n; k += 16) { int w = k >> 4 & 7; particles256(Q + k, n - k < 16 ? n - k : 16, d, w < 4 ? zh : w < 6 ? zr : rec, w >= 4 && w < 6 ? turn2 : turn, 1); } } else if (sets > 1) { u32 at = f % sets * n; if (at < done_) particles256(Q + at, done_ - at < n ? done_ - at : n, d, rec, turn, 2); } else particles256(Q, n, d, rec, turn, f < 130 || f < grown || shape == S_BOING); work_ = now() - t; info(d, 1); sync(); for (i = planes - 1; i > 0; i--) shown[i] = shown[i - 1]; shown[0] = (u32)d; slot = slot == planes ? 0 : slot + 1;
          } }
        while (frames - last < (u32)tick - 1) ; present(); sync(); last = frames; f++; way += tick; counting(shape == S_CHAOS ? n * 3 : n, list[scene].name); tunefill();
        if (work_ > budget / 100 * 93) n -= n / 20; else if (work_ < budget / 100 * 84) { n += n / 50 + 2; grown = f + 70; } if (n > room) n = room; if (n < 60) n = 60;
        if (light && !opt[3] && f % 25 == 24) {        /* as many pictures a second as leave time for particles: black costs little, so that depends on the scene */
            u32 V = E / hz; int want = 1; while (want < 4 && fix * 100 > want * V * 74) want++; if (want < tick && fix * 100 > want * V * 68) want++;
            if (want != tick) { s32 a = (s32)(want * V * 88 / 100 - fix), b = (s32)(tick * V * 88 / 100 - fix); if (a > 0 && b > 0) n = n * (a / 16) / (b / 16 + 1); if (n < 400) n = 400; if (n > room) n = room; tick = want; budget = V * tick; } }
        if (f == 100) { char l[24]; num(l, n, 0); sputs("#I particles "); sputs(l); num(l, tick, 0); sputs(" pictures "); sputs(l); num(l, work_ * 100 / budget, 0); sputs(" load "); sputs(l); sputs("\r\n"); }
    }
    } hush(); W16(0x96) = 0x0180; W16(0x180) = 0x001; released();
}
