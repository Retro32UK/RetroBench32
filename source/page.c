/* SPDX-License-Identifier: GPL-3.0-or-later
   The pages of results, 640 x 256 with 8 colours that the copper changes on the way down. Included by main.c. */
static const struct ref { const char *name, *mhz; u32 dhry; } REF[] = { { "A600  68000", "7", 529 }, { "B2000 68000", "7", 699 }, { "A1200 68EC020", "14", 1217 }, { "A2500 68020", "14", 2056 }, { "A3000 68030", "25", 4628 }, { "A4000 68040", "25", 18246 } };     /* real machines, as SysInfo 4.4 knows them */
enum { INK = 1, SOFT, GOLD, PANEL, EDGE, COOL, HOT };
static u8 *pg; static int paged;        /* where a page is drawn: 0 none is on show, 1 and 2 the first and the second place */
static void box(int x, int y, int w, int h, int c) {
    int p, i; for (; h > 0; h--, y++) for (p = 0; p < 3; p++) { u8 *d = pg + p * 20480 + y * 80 + (x >> 3); int a = x & 7, n = w; u8 m; i = 0;
        if (a) { m = 0xff >> a; if (n < 8 - a) m &= 0xff << (8 - a - n); if (c >> p & 1) d[0] |= m; else d[0] &= ~m; n -= 8 - a; i = 1; }
        if (n >= 8 && ((u32)(d + i) & 1)) d[i++] = c >> p & 1 ? 0xff : 0, n -= 8; { u32 v = c >> p & 1 ? 0xffffffff : 0, *q = (u32 *)(d + i); for (; n >= 32; n -= 32, i += 4) *q++ = v; } for (; n >= 8; n -= 8) d[i++] = c >> p & 1 ? 0xff : 0; if (n > 0) { m = 0xff << (8 - n); if (c >> p & 1) d[i] |= m; else d[i] &= ~m; } }
}
static void big2(int x, int y, const char *s, int c, int size) { for (; *s; s++, x += 8 * size) { const u8 *f = FONT[(u8)*s - 32]; int i, j;
        if (size == 2 && !(x & 15)) { for (i = 0; i < 8; i++) if (f[i]) { u16 w = 0; int p; for (j = 0; j < 8; j++) if (f[i] >> j & 1) w |= 3 << j * 2; for (p = 0; p < 3; p++) { u16 *d = (u16 *)(pg + p * 20480 + (y + i * 2) * 80 + (x >> 3)); if (c >> p & 1) d[0] |= w, d[40] |= w; else d[0] &= ~w, d[40] &= ~w; } } continue; }
        for (i = 0; i < 8; i++) for (j = 0; j < 8; j++) if (f[i] >> (7 - j) & 1) box(x + j * size, y + i * (size > 1 ? size : 1), size, size > 1 ? size : 1, c); } }
static void txt(int x, int y, const char *s, int c) { int p, i; for (; *s; s++, x += 8) { const u8 *f = FONT[(u8)*s - 32]; for (p = 0; p < 3; p++) { u8 *d = pg + p * 20480 + y * 80 + (x >> 3); for (i = 0; i < 8; i++, d += 80) if (c >> p & 1) *d |= f[i]; else *d &= ~f[i]; } } }
static void right(int x, int y, const char *s, int c) { int n = 0; while (s[n]) n++; txt(x - n * 8, y, s, c); }
static void panel(int x, int y, int w, int h, const char *head) { box(x, y, w, h, PANEL); box(x, y, w, 1, EDGE); box(x, y, 2, h, EDGE); box(x, y + h - 1, w, 1, EDGE); box(x + w - 2, y, 2, h, EDGE); if (head) { txt(x + 16, y + 5, head, GOLD); box(x + 16, y + 15, w - 32, 1, EDGE); } }
#define NB 12
static struct { int y, c; u32 v; } bars[NB]; static u32 barmax; static int barpx[NB];
static void growbars(int step) {        /* one after the other, quickly at first */
    int i; for (i = 0; i < NB; i++) { int full = bars[i].v / (barmax / 1000 + 1) * 336 / 1000 + 2, to, k = 40 - (step - i * 3); if (full > 336) full = 336; if (k >= 40) continue; to = k <= 0 ? full : full * (1600 - k * k) / 1600; if (to > barpx[i]) { box(256 + barpx[i], bars[i].y, to - barpx[i], 7, bars[i].c); barpx[i] = to; } } }
static void pagelist(int page) {         /* the colours */
    u16 *const list = (u16 *)(extra + (pg == work ? 0 : 16384)), *c = list; int y, p, i; static const u8 stripe[5] = { 0, 1, 2, 3, 4 }; (void)stripe; lastwait = 0;
    MOVE(0x8e, 0x2c81); MOVE(0x90, 0x2cc1); MOVE(0x92, 0x3c); MOVE(0x94, 0xd4); MOVE(0x102, 0); MOVE(0x104, 0x24); MOVE(0x108, 0); MOVE(0x10a, 0); if (aga) { MOVE(0x1fc, 0); MOVE(0x106, 0x0c00); MOVE(0x10c, 0x11); }
    for (i = 0; i < 8; i++) { MOVE(0x120 + i * 4, (u32)(chip + 0x3f00) >> 16); MOVE(0x122 + i * 4, (u32)(chip + 0x3f00)); }
    for (p = 0; p < 3; p++) { u32 a = (u32)pg + p * 20480; MOVE(0xe0 + p * 4, a >> 16); MOVE(0xe2 + p * 4, a); }
    MOVE(0x180, 0x001); MOVE(0x182, 0xfff); MOVE(0x184, 0x9be); MOVE(0x186, 0xfc4); MOVE(0x188, 0x124); MOVE(0x18a, 0x58c); MOVE(0x18c, page == 8 ? 0 : 0x39e); MOVE(0x18e, 0xe33); MOVE(0x100, 0xb200);
    for (y = 0; y < 256; y++) { static const u16 hot[7] = { 0xfc8, 0xfa5, 0xf73, 0xf42, 0xd22, 0xb12, 0x812 }, cool[7] = { 0xbef, 0x8df, 0x5be, 0x38d, 0x26b, 0x158, 0x146 }; int row = -1, turn = !(y & (aga ? 3 : 1));
        if (page != 1 && page != 8) for (i = 0; i < (page ? NB : 7); i++) if (y >= bars[i].y && y < bars[i].y + 7) row = y - bars[i].y;
        if (!turn && row < 0 && !(y >= 6 && y <= 24)) continue; c = cwait(c, y); if (turn) { c = shade(c, 0x180, y, 0); c = shade(c, 0x188, y, 1); }
        if (y >= 6 && y < 24) MOVE(0x186, SHINE[(y - 6) / 3]); if (y == 24) MOVE(0x186, 0xfc4);
        if (row >= 0) { MOVE(0x18c, cool[row]); MOVE(0x18e, hot[row]); } }
    *c++ = 0xffff; *c++ = 0xfffe; { u32 f = frames; while (frames == f) ; } W32(0x80) = (u32)list; if (!paged) W16(0x88) = 0; W16(0x96) = 0x8180; { u32 f = frames; while (frames == f) ; } paged = pg == work ? 1 : 2;
}
static void hex(char *o, u32 v) { int i; *o++ = '$'; for (i = 28; i >= 0; i -= 4) *o++ = "0123456789ABCDEF"[v >> i & 15]; *o = 0; }
static void line2(int y, const char *n, const char *v) { txt(24, y, n, SOFT); txt(136, y, v, INK); }
static void header(const char *t) { int i, y; sync(); ptrs = 0; if (!paged) { W16(0x96) = 0x0180; W16(0x180) = 0x001; } pg = work + (paged == 1 ? 61440 : 0); for (i = 0; i < 61440 / 4; i++) ((u32 *)pg)[i] = 0;      /* the old page stays on show until the new one is complete */
    big2(32, 7, t, GOLD, 2); for (i = 0; i < 5; i++) { static const u8 col[5] = { HOT, GOLD, INK, COOL, SOFT }; for (y = 0; y < 16; y++) box(540 + i * 14 + (16 - y), 7 + y, 10, 1, col[i]); } }     /* stripes, not bars */
static void spec(void); static int input(void); static int early;      /* a key while the bars still grow is not lost */
#ifndef PARTDEMO
static int overclocked;        /* oc.c */
#pragma GCC push_options
#pragma GCC optimize("Os")      /* nothing here is measured, and an Amiga with 1 MB has none to spare */
#include "which.c"
#include "qr.c"
#pragma GCC pop_options
#endif
/* Divide before scaling. Share the calculation with the saved comparisons. */
static u32 __attribute__((noinline)) ratio100(u32 v, u32 ref) { return v / ref * 100 + v % ref * 100 / ref; }
static char *short2(char *o, u32 v, u32 much) { return v < much ? num(o, v, 2) : num(o, v / 100, 0); }       /* two decimals, if there is room for them */
static void summary(int page) {        /* 0: the photo */
    int i; char l[60], *o;
#ifndef PARTDEMO
    if (!page) { header("RetroBench32"); photo(); return; }
#endif
    header("RetroBench32"); l[0] = '1' + page; l[1] = 0; put(l + 1, " / 8"); txt(440, 14, l, SOFT); page--;
    if (!page) {
        panel(328, 34, 304, 104, "SPEED"); panel(8, 144, 624, 92, "DHRYSTONES AGAINST REAL MACHINES (AS SYSINFO 4.4, NOT XSYSINFO)");
        spec();
        if (!dhrys) txt(400, 84, "not measured yet", GOLD); else { num(l, dhrys, 0); big2(352, 51, l, INK, 2); txt(dhrys > 999999 ? 474 : 456, 59, "Dhrystones", SOFT); short2(l, mips, 100000); big2(352, 69, l, INK, 2); txt(456, 77, "MIPS", SOFT); if (xdhrys) { o = num(put(l, "xSysInfo: "), xdhrys, 0); o = put(o, ", MIPS "); short2(o, ratio100(xdhrys, 1757), 100000); txt(352, 88, l, GOLD); } if (fpu) { short2(l, mflops, 100000); big2(352, 98, l, INK, 2); } else txt(352, 104, "no FPU", INK); txt(456, 104, "MFLOPS", SOFT); o = short2(l, chipspeed, 10000); put(o, " x A600"); txt(352, 122, l, INK); txt(456, 122, "Chip memory read", SOFT); }
        for (i = 7; i < NB; i++) barpx[i] = 336, bars[i].v = 0; barmax = dhrys > 18246 ? dhrys : 18246; for (i = 0; i < 7; i++) { int y = 163 + i * 10; bars[i].y = y; bars[i].c = i ? COOL : HOT; bars[i].v = i ? REF[i - 1].dhry : dhrys; barpx[i] = 0; txt(24, y, i ? REF[i - 1].name : "THIS AMIGA", i ? SOFT : INK); if (i) { right(160, y, REF[i - 1].mhz, SOFT); if (dhrys) { u32 d = REF[i - 1].dhry, v = dhrys < 20000000 ? dhrys * 100 / d : 0; o = put(l, "x "); if (v < 10000) num(o, v, 2); else num(o, v / 100, 0); right(240, y, l, INK); } } else { o = num(l, dhrys, 0); right(240, y, l, INK); } }
    } else if (page == 2) {
        int k = 0, any = 0; u32 mp = 0, busy = 0; for (i = 0; i < NB; i++) { bars[i].y = 52 + i * 9; bars[i].v = 0; barpx[i] = 336; bars[i].c = COOL; }
        panel(8, 34, 624, 126, "CDXL FILM OUT OF MEMORY: PICTURES A SECOND"); panel(8, 166, 624, 70, "MP3, 44.1 kHz STEREO, 128 kbit/s"); barmax = 100;
        for (i = 0; i < nr; i++) if (R[i].name[0] == 'C' && R[i].name[1] == 'D' && k < NB) { u32 v = R[i].value; bars[k].v = v; barpx[k] = 0; bars[k].c = v >= 250 ? HOT : COOL; if (v > barmax) barmax = v; txt(24, bars[k].y, R[i].name + 5, SOFT); num(l, v, 1); right(240, bars[k].y, l, INK); k++; }
        { int x = 256 + 250 * 336 / (barmax > 250 ? barmax : 250); if (barmax >= 250) { for (i = 52; i < 158; i += 4) box(x, i, 2, 2, GOLD); txt(520, 39, ". . 25 fps", GOLD); } }
        if (!k) txt(280, 90, "not measured yet", GOLD); for (i = 0; i < nr; i++) if (R[i].name[0] == 'M' && R[i].name[1] == 'P') { if (any++) busy = R[i].value; else mp = R[i].value; }
        if (!mp) txt(280, 196, "not measured yet", GOLD); else { o = num(l, mp, 3); put(o, " x"); big2(32, 188, l, INK, 2); txt(200, 196, "as fast as it is played", SOFT); if (busy) { o = put(l, "30 seconds played live: processor busy "); o = num(o, busy, 1); put(o, " %"); txt(32, 212, l, INK); } else txt(32, 212, "too slow to play it live", INK); }
        for (i = 0; i < nr; i++) if (R[i].name[0] == 'M' && R[i].name[1] == 'o') { o = put(l, "In mono at 11 kHz, as low as it goes: "); o = num(o, R[i].value, R[i].dec); put(o, " x"); txt(32, 224, l, INK); break; }
#ifndef PARTDEMO
    } else if (page == 3) three(); else if (page == 4) hardware(); else if (page == 5) cards(); else if (page == 6) drives(); else {
#else
    } else {
#endif
        static const struct { const char *first, *head; u8 col, extra; } H[] = { { "Floppy", "DISK AND MEMORY", 0 }, { "Unpack", "PROCESSOR AT WORK", 0 }, { "Particles", "PARTICLES", 1 }, { "Mixing", "SOUND", 1 }, { "Blitter", "CUSTOM CHIPS", 1 } }; int y[2] = { 38, 38 }, col = 0, k, head = 0;
        panel(8, 34, 304, 202, 0); panel(328, 34, 304, 202, 0);
        for (i = 0; i < nr; i++) { struct res *r = &R[i]; const char *q = r->name; if ((r->sect == 0 && q[0] != 'F' && q[0] != 'H') || (q[0] == 'C' && q[1] == 'D') || r->sect == 50 || (q[0] == 'F' && q[5] == '4')) continue;      /* the films have a page of their own, the 4 MB are with the memory */
            for (k = 0; k < 5; k++) { const char *u = H[k].first, *w = q; while (*u && *u == *w) u++, w++; if (!*u && head != k + 1) { head = k + 1; col = H[k].col; if (y[col] > 40) y[col] += 4; txt(col * 320 + 24, y[col], H[k].head, GOLD); y[col] += 10; } }
            txt(col * 320 + 24, y[col], q, SOFT); num(l, r->value, r->dec); right(col * 320 + 232, y[col], l, INK); { const char *u = r->unit; for (o = l; *u && *u != ','; ) *o++ = *u++; *o = 0; } txt(col * 320 + 240, y[col], l, SOFT); y[col] += 9; }
    }
    txt(24, 243, "CLICK, FIRE, LEFT, RIGHT: OTHER PAGES", INK); right(616, 243, "RIGHT BUTTON, ESC: MENU", INK); if (page == 1 || page > 2) { pagelist(1); } else { pagelist(page); for (i = 0; i <= 76; i++) { u32 f = frames; while (frames == f) ; growbars(i); if (!early && (early = input())) { growbars(i = 76); } } }
}
#define HDCHAR(c) ((c) >= 32 && (c) < 127 ? (c) : '?')
static const char *cachetext(void) { return cpukind < 3 ? "none" : cached > 0 ? "works" : cached < 0 ? (cpukind < 4 ? "no effect" : !bt->chipok ? "no effect, MMU is on" : (u32)bt->fast < 0x1000000 ? "off below 16 MB" : "no effect") : "no fast memory"; }
static void spec(void) {
    int i; char l[60], *o; static const char *const c[] = { "68000", "68010", "68020", "68030", "68040", "68060" }; u32 a = (u32)_image; panel(8, 34, 304, 104, "THIS AMIGA");
        o = put(l, cpukind == 5 && !fpu ? "68LC060" : cpukind == 4 && !fpu ? "68LC040" : cpukind == 2 && bt->freefast == 0 && aga ? "68EC020" : c[cpukind]); o = put(o, "  "); o = num(o, mhz, 2); put(o, " MHz"); line2(52, "Processor", l);
        line2(61, "FPU", fpu ? "yes" : "none"); 
#ifndef PARTDEMO
        kick(l); line2(70, "Kickstart", l);
#endif
        o = put(l, aga ? "AGA" : W16(4) & 0x2000 ? "ECS" : "OCS"); put(o, hz == 50 ? ", PAL" : ", NTSC"); line2(79, "Chips", l);
        o = num(l, bt->freechip >> 10, 0); put(o, " KB free"); line2(88, "Chip memory", l); o = num(l, bt->freefast >> 10, 0); put(o, " KB free"); line2(97, "Other memory", l);
        o = put(l, a < 0x200000 ? "chip " : a >= 0xc00000 && a < 0xe00000 ? "slow " : "fast "); hex(o, a); line2(106, "Program at", l); line2(115, "Data cache", cachetext());
    if (bt->hdspeed) { o = num(l, bt->hdspeed, 0); o = put(o, " KB/s "); if (bt->hdname) for (i = 0; bt->hdname[i] && bt->hdname[i] != '.' && i < 8; i++) *o++ = HDCHAR(bt->hdname[i]); *o = 0; line2(124, "Hard disk", l); } else line2(124, "Hard disk", "not found");
}
