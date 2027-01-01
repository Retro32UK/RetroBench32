/* SPDX-License-Identifier: GPL-3.0-or-later
   RetroBench32: takes the machine over, runs the tests, shows the results and sends them out of the serial port (9600 8N1). */
#include "bench.h"
#include "sys.h"
#include "b/tab.h"
const short BSIN[1280] = {
#include "b/sin.h"
};
#undef COS
#undef SN
#define COS(a) SIN[((a) & 1023) + 256]
#define SN(a) SIN[(a) & 1023]
#define W16(a) (*(volatile u16 *)(0xdff000 + (a)))
#define W32(a) (*(volatile u32 *)(0xdff000 + (a)))
#define CIAA(r) (*(volatile u8 *)(0xbfe001 + (r) * 256))
#define CIAB(r) (*(volatile u8 *)(0xbfd000 + (r) * 256))
struct boot { u8 *chip; u8 *assets; u8 *fast; u32 fastsize; u32 attn; u32 loadlines; u32 loadbytes; u32 main; u32 songsize; u32 freechip; u32 freefast; u32 chipok; u8 *song; u32 hdspeed; const char *hdname; };
/* memory that is only written to for a while: by way of the write buffer, as the libraries of the 68040 and 68060 do it */
#define BUFFERED(x) do { if (bt->chipok) chipmode(0xc060); x; if (bt->chipok) chipmode(0xc040); } while (0)
struct asset { u32 off, size; };
enum { A_FILM, A_PACK, A_LOGOS, A_COUNT };
extern void hotread(void *, u32), chase(void *, u32), fill(void *, u32); extern int catch_fpu(void); extern void idle(void); extern u32 pcr(void); extern u32 chipread(const void *, u32 longs); extern void bcopy32(const void *, void *, u32 blocks); extern u8 _image[];
#define TICKS_PAL 709379UL
#define TW 80
#define TH 128
#define COPSIZE 2048
#ifndef PARTDEMO
#define LOWTRAP(on) lowtrap(on)
static void lowtrap(int on);
#else
#define LOWTRAP(on)
#endif
#define RELEASE "1.24"      /* what is being worked on */
#define BUILD "001"         /* the debug versions on the way there: one more for each that is given to anybody */
#ifdef DEBUGDISK
#define VERSION RELEASE "." BUILD
#define KIND " DEBUG"
#else
#define VERSION RELEASE
#define KIND ""
#endif
#define WORK 0x4000
#define WORKSIZE 0x28000
#define EXTRA (WORK + WORKSIZE)       /* 80 KB more */

static struct boot *bt; static const struct cpu *cpu; static u8 *chip, *text, *work, *extra; static u16 *cop; static const struct asset *as;
static u32 E; static int hz, aga, is020, fpu, cpukind; static volatile u32 frames; static volatile int flipped; static u16 *ptrs; static u32 shown[8]; static int depth;
static u8 big[PMAX * sizeof(struct part)] __attribute__((aligned(16), section(".bss.big"))); static u8 texture[16384] __attribute__((aligned(4)));
static s16 rec[512]; static u32 rnd = 12345; 
static u32 rand32(void) { rnd = rnd * 1103515245UL + 12345; return rnd >> 8; }
#define asset(n) (bt->assets + as[n].off)

/* --- time: two timers of the CIA in a row, about 1.4 microseconds a step */
/* In a fast emulator the second timer can lag behind when the first one starts anew: for a moment it is 65536 steps too early. A test that began just then would
   seem to have taken an hour and a half. So time never goes back */
static u32 lastnow;
static u32 now(void) {
    u8 a, b, c, d; u32 v;
    do { a = CIAA(7); b = CIAA(6); c = CIAA(5); d = CIAA(4); } while (a != CIAA(7) || b != CIAA(6) || c != CIAA(5));
    v = ~((u32)a << 24 | (u32)b << 16 | (u32)c << 8 | d); if (lastnow - v - 1 < 0x20000) return lastnow; return lastnow = v;
}
static void timer(void) { CIAA(13) = 0x7f; CIAA(14) = 0; CIAA(15) = 0; CIAA(4) = CIAA(5) = CIAA(6) = CIAA(7) = 0xff; CIAA(15) = 0x51; CIAA(14) = 0x11; lastnow = 0; }
static u32 perdiv(u32 count, u32 ticks, u32 scale, u32 divisor) {       /* count * scale per second, divided by a power of ten */
    while (count > 0xffffffffUL / scale) { count >>= 1; ticks >>= 1; }
    count *= scale; { u32 q = 0, r = 0; int i; if (!ticks) ticks = 1;     /* count * E / ticks in 64 bits */
        u32 hi = 0, lo = 0, m = E; for (i = 31; i >= 0; i--) { hi = hi << 1 | lo >> 31; lo <<= 1; if (count >> i & 1) { lo += m; if (lo < m) hi++; } }
        /* For MHz and MFLOPS, move factors of ten into ticks until the quotient fits.
           Each time ticks <= hi < E, so ten times ticks still fits. */
        if (divisor > 1) {
            while (hi >= ticks && divisor > 1) { ticks *= 10; divisor /= 10; }
            if (hi >= ticks) return 0xffffffffUL;
        }
        for (i = 31; i >= 0; i--) { r = r << 1 | (hi >> i & 1); if (r >= ticks) r -= ticks; }
        for (i = 31; i >= 0; i--) { int o = r >> 31; r = r << 1 | (lo >> i & 1); q <<= 1; if (o || r >= ticks) { r -= ticks; q |= 1; } } return divisor == 1 ? q : q / divisor; }
}
static u32 per(u32 count, u32 ticks, u32 scale) { return perdiv(count, ticks, scale, 1); }
/* --- serial port and text */
static void sputc(char c) { int n = 20000; while (!(W16(0x18) & 0x2000) && n--) ; W16(0x30) = 0x100 | (u8)c; }
static void sputs(const char *s) { while (*s) sputc(*s++); }
static char *num(char *o, u32 v, int dec) {     /* dec: how many of the digits are behind the point */
    char t[12]; int n = 0; do { t[n++] = '0' + v % 10; v /= 10; } while (v || n <= dec); while (n--) { *o++ = t[n]; if (n == dec && dec) *o++ = '.'; } *o = 0; return o;
}
static void hex(char *o, u32 v);
static char *put(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }
/* the two strips, 640 wide: one large line in each, and a small one below */
static void small(int x, int line, const char *t) { for (; *t; t++, x++) { int i; for (i = 0; i < 8; i++) text[(line + i) * TW + x] = FONT[(u8)*t - 32][i]; } }
static void large(int x, int line, const char *t) { for (; *t; t++, x += 2) { int i, k; for (i = 0; i < 16; i++) { int b = FONT[(u8)*t - 32][i >> 1], w = 0; for (k = 7; k >= 0; k--) w = w << 2 | (b >> k & 1) * 3; text[(line + i) * TW + x] = w >> 8; text[(line + i) * TW + x + 1] = w; } } }
static void clearline(int y) { int i, a = y < 3 ? 0 : y == 30 ? 45 : 24, b = y < 3 ? 24 : y == 30 ? 56 : 45; for (i = a * TW / 4; i < b * TW / 4; i++) ((u32 *)text)[i] = 0; }
static void centre(int y, const char *s) { int n = 0; while (s[n]) n++; if (y == 29 && n <= 40) large(40 - n, 26, s); else small((TW - n) >> 1, y == 29 ? 32 : 46, s); }
void hdsmall(u8 *plane, int x, int y, const char *t) { for (; *t; t++, x++) { int i; for (i = 0; i < 8; i++) plane[(y + i) * TW + x] = FONT[(u8)*t - 32][i]; } }
/* --- the blitter */
static void bw(void) { (void)W16(2); while (W16(2) & 0x4000) ; }
static void bclear(void *d, int words, int lines) { bw(); W16(0x40) = 0x0100; W16(0x42) = 0; W32(0x54) = (u32)d; W16(0x66) = 0; W16(0x58) = lines << 6 | (words & 63); }
/* --- the picture: title above, 200 lines of the test, a line of results below */
enum { I_UP = 1, I_DOWN = 2, I_LEFT = 4, I_RIGHT = 8, I_GO = 16, I_BACK = 32, I_FPS = 64 };
static volatile u8 ikeys, khit;         /* the keys that are down, and those pressed since somebody asked */
static void keys(void) {                /* 50 times a second, whatever else goes on: an unanswered keyboard falls silent. The answer lasts until the next picture */
    static u8 answering; u8 k, m = 0, up; if (answering) { CIAA(14) &= ~0x40; answering = 0; return; }
    if (!(CIAA(13) & 8)) return; k = ~CIAA(12); k = k >> 1 | k << 7; CIAA(14) |= 0x40; answering = 1; up = k & 128; k &= 127;
    if (k == 0x4c) m = I_UP; if (k == 0x4d) m = I_DOWN; if (k == 0x4f) m = I_LEFT; if (k == 0x4e) m = I_RIGHT; if (k == 0x40 || k == 0x44) m = I_GO; if (k == 0x45) m = I_BACK; if (k == 0x23) m = I_FPS;
    if (up) ikeys &= ~m; else ikeys |= m, khit |= m;
}
static void (*volatile onframe)(void);        /* what else is to be done 50 times a second */
void vblank(void) {
    frames++; keys(); if (onframe) onframe();
    if (!flipped) { int i; u16 *p = ptrs; if (p) for (i = 0; i < depth; i++) { p[0] = shown[i] >> 16; p[2] = shown[i]; p += 4; } flipped = 1; }
}
static void sync(void) { while (!flipped) ; }
static void present(void) { flipped = 0; }        /* what is in shown[] is there from the next picture on */
static void showplanes(u8 *p, u32 step) { int i; for (i = 0; i < depth; i++) shown[i] = (u32)p + step * i; }
#define MOVE(r, v) *c++ = r, *c++ = v
static int lastwait;
static u16 *cwait(u16 *c, int line) { int y = 44 + line; int l = lastwait; lastwait = y; if (y >= 256 && l < 256) { *c++ = 0xffdf; *c++ = 0xfffe; } *c++ = (y & 255) << 8 | 7; *c++ = 0xfffe; return c; }
static u16 *tplane(u16 *c, int row) { u32 a = (u32)text + row * TW * 8; MOVE(0xe0, a >> 16); MOVE(0xe2, a); return c; }
/* the background of every page: from blue to violet on the way down, in 24 bits where there are any, else in lines that take turns. dim: that of the boxes */
static u16 *shade(u16 *c, int reg, int y, int dim) {
    static const u8 key[4][4] = { { 0, 10, 12, 44 }, { 60, 16, 24, 96 }, { 160, 42, 18, 88 }, { 255, 62, 16, 66 } }; int k = y < 60 ? 0 : y < 160 ? 1 : 2, i; u16 h = 0, l = 0;
    for (i = 1; i < 4; i++) { int a = key[k][i], v = a + ((int)key[k + 1][i] - a) * (y - key[k][0]) / (key[k + 1][0] - key[k][0]); if (dim) v = v * 9 >> 4; if (!aga && (v += y & 2 ? 10 : 2) > 255) v = 255; h = h << 4 | v >> 4; l = l << 4 | (v & 15); }
    MOVE(reg, h); if (aga) { MOVE(0x106, 0x0e00); MOVE(reg, l); MOVE(0x106, 0x0c00); } return c;
}
static const u16 SHINE[6] = { 0xfff, 0xdef, 0xaff, 0x7cf, 0x59e, 0x37d };
/* d planes and bplcon0 as given for the test's part, with a strip of text above and below. Returns where to go on in the list for the middle part */
static void screen(int d, u16 con0, int wide, u16 *(*middle)(u16 *), int unused) {
    u16 *c = cop; int i, y; lastwait = 0; (void)unused;
    sync(); ptrs = 0; W16(0x96) = 0x0180; W16(0x180) = 0x001; depth = d;
    MOVE(0x8e, 0x2c81); MOVE(0x90, 0x2cc1); MOVE(0x92, 0x3c); MOVE(0x94, 0xd4); MOVE(0x102, 0); MOVE(0x104, 0x24); MOVE(0x108, 0); MOVE(0x10a, 0); if (aga) { MOVE(0x1fc, 0); MOVE(0x106, 0x0c00); MOVE(0x10c, 0x11); }
    for (i = 0; i < 8; i++) { MOVE(0x120 + i * 4, (u32)(chip + 0x3f00) >> 16); MOVE(0x122 + i * 4, (u32)(chip + 0x3f00)); }
    c = tplane(c, 0); MOVE(0x100, 0x9200); MOVE(0x182, 0xfff); c = shade(c, 0x180, 0, 0);
    for (y = 2; y < 20; y += 2) { c = cwait(c, y); c = shade(c, 0x180, y, 0); if (y >= 4 && (y - 4) / 3 < 6) MOVE(0x182, SHINE[(y - 4) / 3]); }
    c = cwait(c, 21); MOVE(0x100, 0x0200); MOVE(0x180, 0x58c);
    c = cwait(c, 22); MOVE(0x180, 0); MOVE(0x92, 0x38); MOVE(0x94, 0xd0);
    if (con0) {
        if (con0 & 0x8000) { MOVE(0x92, 0x3c); MOVE(0x94, 0xd4); }
        if (wide) { MOVE(0x1fc, 3); MOVE(0x92, 0x38); MOVE(0x94, wide == 2 ? 0xa0 : 0xc8); }        /* 2: 320 wide, 64 bits at a time, as games on AGA do it */
        ptrs = c + 1; for (i = 0; i < d; i++) { MOVE(0xe0 + i * 4, shown[i] >> 16); MOVE(0xe2 + i * 4, shown[i]); }
        MOVE(0x182, 0);         /* patched by colours() */
        c = cwait(c, 24); MOVE(0x100, con0);
    } else if (!middle) for (y = 22; y < 224; y += aga ? 4 : 2) { c = cwait(c, y); c = shade(c, 0x180, y, 0); }
    if (middle) c = middle(c);
    c = cwait(c, 224); MOVE(0x100, 0x0200); MOVE(0x180, 0x58c); if (aga) MOVE(0x1fc, 0); MOVE(0x92, 0x3c); MOVE(0x94, 0xd4); MOVE(0x108, 0); MOVE(0x10a, 0); c = tplane(c, 3); MOVE(0x182, 0xfc4);
    c = cwait(c, 225); c = shade(c, 0x180, 225, 0); MOVE(0x100, 0x9200);
    for (y = 228; y < 256; y += 4) { c = cwait(c, y); c = shade(c, 0x180, y, 0); if (y == 244) MOVE(0x182, 0x9be); }
    *c++ = 0xffff; *c++ = 0xfffe;
    W32(0x80) = (u32)cop; { u32 f = frames; while (frames == f) ; } W16(0x88) = 0; W16(0x96) = 0x8180;
}
static u16 col1;
static void colour(int n, u32 rgb) {       /* 24 bits where there are any */
    u16 h = (rgb >> 12 & 0xf00) | (rgb >> 8 & 0xf0) | (rgb >> 4 & 15), l = (rgb >> 8 & 0xf00) | (rgb >> 4 & 0xf0) | (rgb & 15);
    if (n == 1) { u16 *c = ptrs; if (c) { c += depth * 4 - 1; if (c[0] == 0x182) c[1] = h; } col1 = h; return; }
    if (!aga) { if (n < 32) W16(0x180 + n * 2) = h; return; }
    { u32 v; do v = W32(4) >> 8 & 0x1ff; while (v < 70 || v > 255); }       /* not while the copper sets colours itself */
    W16(0x106) = (n >> 5) << 13 | 0x0c00; W16(0x180 + (n & 31) * 2) = h; W16(0x106) = (n >> 5) << 13 | 0x0e00; W16(0x180 + (n & 31) * 2) = l; W16(0x106) = 0x0c00;
}
static u32 mixc(u32 a, u32 b, int k) { int r = (a >> 16 & 255) + ((((int)(b >> 16 & 255) - (int)(a >> 16 & 255)) * k) >> 8), g = (a >> 8 & 255) + ((((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * k) >> 8), l = (a & 255) + ((((int)(b & 255) - (int)(a & 255)) * k) >> 8); return (u32)r << 16 | (u32)g << 8 | l; }
static void ramp(void) {        /* a warm palette for the chunky pictures: 256 colours, or 32 */
    static const u32 key[5] = { 0x050318, 0x4a1370, 0xd03a5a, 0xffb040, 0xfffbe0 }; int i, n = depth > 5 ? 256 : 32;
    for (i = 0; i < n; i++) { int k = i * (1024 / n); colour(i, mixc(key[k >> 8], key[(k >> 8) + 1], k & 255)); }
}
/* --- the list of results */
#define MAXR 72
static struct res { const char *name, *unit; u32 value; u8 dec, sect; } R[MAXR]; static int nr, sect, count; static int cached, uncached, unsteady; static const char *title;
static u32 figure(const char *n) { int i; for (i = 0; i < nr; i++) { const char *a = R[i].name, *b = n; while (*a && *a == *b) a++, b++; if (*a == *b) return R[i].value; } return 0; }
/* Some emulators give no sign of themselves. But on an Amiga a picture takes time away from the processor in chip memory, a fifth at the very least, and its
   blitter manages about 40 filled pictures a second. Where neither is so, the chips are not the real ones: an emulator, or an FPGA.
   And no Amiga reads its chip memory at 8 MB a second (the fastest has 6.9): there the chips are emulated, on a PiStorm too */
static char *onat;
#ifdef PARTDEMO
#define onname() ""
#else
static const char *onname(void);
#endif
static void suspect(void) { int was = known.on; u32 all = figure("Bus left, no load"), left = figure("Bus left, planes"); if (!known.on && all && left >= all / 100 * 93 && figure("Filled vectors") >= 460) known.on = ON_OTHER;
    if (figure("Chip read") > 8000) { if (!known.on) known.on = ON_OTHER; else if (known.on == ON_PISTORM) known.on = ON_PIALL; } if (known.on != was && onat) put(onat, onname()); }
static void result(const char *name, u32 value, int dec, const char *unit) {
    char l[60], *o; struct res *r; int at = 0, k; while (at < nr && R[at].name != name) at++; if (at == nr) { if (nr == MAXR) return; for (at = 0; at < nr && R[at].sect <= sect; at++) ; for (k = nr++; k > at; k--) R[k] = R[k - 1]; } r = &R[at]; r->name = name;      /* in the order of the tests, whichever ran first */ r->unit = unit; r->value = value; r->dec = dec; r->sect = sect;
    o = put(l, name); o = put(o, ": "); o = num(o, value, dec); o = put(o, " "); put(o, unit); clearline(29); clearline(30); centre(29, l);
    sputs("#R "); sputs(l); sputs("\r\n"); suspect();
}
static void section(const char *name) { char l[48], *o; screen(0, 0, 0, 0, 0); clearline(0); clearline(29); clearline(30); o = num(l, count + 1, 0); o = put(o, "  "); put(o, name); large(3, 4, l); small(65, 8, "RetroBench32"); title = name; }
static void go(void) { sputs("#S "); sputs(title); sputs("\r\n"); }       /* the host can time what lies between #S and #E */
static void hold(int n) { u32 f = frames; while (frames - f < (u32)n && (CIAA(0) & 0x40)) idle(); }
#ifndef PARTDEMO
static char *straytext(char *o);
#endif
#ifdef DEBUGDISK
/* has anything written over the program, or does the memory it is in forget? A sum for every KB, taken at the start. 0: no, else 1 + where */
static u32 codesum[512];
static u32 codechanged(void) {
    extern u8 _start[], _codeend[]; static int known_; u32 *p = (u32 *)_start, bad = 0; int n = (_codeend - _start) >> 10, i, k; if (n > 512) n = 512;
    for (i = 0; i < n; i++) { u32 s = 0; for (k = 0; k < 256; k++) s = (s << 1 | s >> 31) + *p++; if (!known_) codesum[i] = s; else if (s != codesum[i] && !bad) bad = (i << 10) + 1; } known_ = 1; return bad;
}
#endif
static void done(void) {
    sputs("#E\r\n"); sect++; count++;
#ifdef DEBUGDISK
    { u32 c = codechanged(); char l[60]; if (c) { hex(put(l, "PROGRAM CHANGED AT "), c - 1); clearline(29); centre(29, l); sputs("#X "); sputs(l); sputs("\r\n"); hold(hz * 10); } }
#endif
#ifndef PARTDEMO
    { static u32 told; extern u32 strays; if (strays != told) { char l[100]; told = strays; straytext(l); clearline(29); clearline(30); centre(29, l); sputs("#X "); sputs(l); sputs("\r\n"); hold(hz * 4); } }
#endif
    hold(hz * 3 / 2);
}        /* time to read it */
#define SECS(n) (E * (n))

/* ===== the tests ===== */
static void bare(int d, u16 con0, int wide); static void big2(int x, int y, const char *s, int c, int size);
__asm__(".globl Arr_2_Glob\n.set Arr_2_Glob, texture"); extern int dhry21_init(void); extern void dhry21(u32); static u32 mhz, dhrys, xdhrys, mips, mflops, chipspeed;
/* How often in a while, and how long that took exactly. A look at the clock goes out to the CIA and takes 20 microseconds on a PiStorm: as long as reading 256 KB of its
   memory. So there are 50 ms or so between two looks. Where it is so was found by Origin-m68k, from the Dhrystones 2.1 */
static u32 timed(void (*f)(u32), u32 len, u32 *ticks) {
    u32 n = 1, t, u, all = 0, least = len / 8 < E / 20 ? len / 8 : E / 20; for (;;) { t = now(); f(n); u = now() - t; if (u > least) break; n *= 2; }
    t = now(); do { f(n); all += n; } while (now() - t < len); *ticks = now() - t; return all;
}
static u32 batch(void (*f)(u32), u32 *ticks) { return timed(f, SECS(5), ticks); }
static void t_sys(void) {
    static const u16 cyc[6] = { 818, 818, 208, 208, 103, 101 }; u32 t, n;
    section("PROCESSOR"); screen(0, 0, 0, 0, 0); go();
    n = batch(adds, &t); mhz = perdiv(n, t, cyc[cpukind], 10000); result("Clock", mhz, 2, "MHz");
    depth = 3; for (n = 0; n < 61440 / 4; n++) ((u32 *)work)[n] = 0; big2(160, 112, "THE PROCESSOR AT WORK", 1, 2); showplanes(work, 20480); bare(3, 0xb200, aga); colour(1, 0x88aaee); colour(0, 0x000011);      /* the kind of picture that SysInfo has on show meanwhile: it takes its share of the bus */
    n = batch(dhry, &t); dhrys = per(n, t, 1); screen(0, 0, 0, 0, 0); result("Dhrystones", dhrys, 0, "as SysInfo"); mips = dhrys * 100 / 958; result("MIPS", mips, 2, "as SysInfo");
    dhry21_init(); n = timed(dhry21, SECS(3), &t); xdhrys = per(n, t, 1); result("Dhrystones 2.1", xdhrys, 0, "as xSysInfo");       /* to compare with only: it is in no score */
    if (fpu) { n = batch(fpu_ops, &t); mflops = perdiv(n, t, 20, 10000); result("MFLOPS", mflops, 2, "add+mul"); }
    done();
}
/* the pieces of the memory tests, n of them */
static u8 *mem_; static u32 memat;
static void mread(u32 n) { while (n--) { chipread(mem_, 16384); chipread(mem_, 16384); } }
static void mhot(u32 n) { hotread(mem_, 128 * n); }
static void mfill(u32 n) { while (n--) fill(mem_, 65536); }
static void mcopy(u32 n) { BUFFERED(while (n--) bcopy32(mem_, mem_ + 32768, 512)); }
static void mchase(u32 n) { while (n--) chase(mem_, 256); }
static void mread4(u32 n) { while (n--) chipread(mem_ + (memat++ << 16 & 4194303), 16384); }
static void mfill4(u32 n) { while (n--) fill(mem_ + (memat++ << 16 & 4194303), 65536); }
static void mchase4(u32 n) { while (n--) chase(mem_ + (memat++ << 18 & 4194303), 256); }
static u32 kbs(void (*f)(u32), u8 *p, u32 len, u32 kb) { u32 t, n; mem_ = p; memat = 0; n = timed(f, len, &t); return per(n, t, kb); }
static u32 fastread(u8 *f, u32 len) { return kbs(mread, f, len, 128); }
static u32 cacheread(u32 len) { return kbs(mhot, bt->fast, len, 64); }
static u32 nsec(void (*f)(u32), u8 *p, u32 len) { u32 t, n; mem_ = p; memat = 0; n = timed(f, len, &t) * 4; t = t * 1000 / n * 10 / (E / 1000 * 1024 / 100); return t ? t : 1; }        /* for one of 4096 */
/* Kickstart leaves the data cache of a 68030 off, and only SetPatch puts it on: started from the disk it would never be. So it is done here, once it is
   certain that this card keeps the chip memory and the registers out of the cache: they change without the processor knowing */
static void hex(char *o, u32 v);
static u32 cacr(u32 off, u32 on) { u32 v; __asm__ volatile(".word 0x4e7a,0x0002\n\tand.l %1,%%d0\n\tor.l %2,%%d0\n\t.word 0x4e7b,0x0002\n\tnop\n\tmove.l %%d0,%0" : "=&r"(v) : "di"(~off), "di"(on) : "d0", "cc", "memory"); return v; }
static void datacache(void) {
    volatile u32 *p = (volatile u32 *)(work + 1024); u32 i, a, ok = 1; u16 sr, h; if (cpukind != 3) return; bw(); for (i = 0; i < 16; i++) p[i] = 0x12345678;
    __asm__ volatile("move.w %%sr,%0\n\tor.w #0x700,%%sr" : "=d"(sr) : : "cc", "memory"); cacr(0, 0x2909);
    for (i = a = 0; i < 16; i++) a |= p[i] ^ 0x12345678; bclear((void *)p, 2, 16); for (i = 0; i < 2000; i++) (void)W16(2);
    for (i = 0; i < 16; i++) a |= p[i]; if (a) ok = 0; h = W16(6); for (i = 0; i < 2000 && W16(6) == h; i++) ; if (i == 2000) ok = 0; a = now(); for (i = 0; i < 2000 && now() == a; i++) ; if (i == 2000) ok = 0;
    if (!ok) cacr(0x2100, 0x0808); __asm__ volatile("move.w %0,%%sr" : : "d"(sr) : "cc", "memory"); { char l[12]; hex(l, cacr(0, 0)); sputs(ok ? "#DC on " : "#DC off "); sputs(l); sputs("\r\n"); }
}
static void look(void) {           /* before the menu: the clock, and whether the cache holds data */
    static const u16 cyc[6] = { 818, 818, 208, 208, 103, 101 }; u32 t, n, a, b; n = timed(adds, SECS(1) / 4, &t); mhz = perdiv(n, t, cyc[cpukind], 10000); uncached = 0;
    if ((cpukind == 2 || cpukind == 3) && known.on != ON_UAE && known.on != ON_PISTORM && known.on != ON_PIALL && known.on != ON_BIGMIG) { extern void divs_(u32); u32 m; t = now(); n = 0; do { divs_(40); n += 40; } while (now() - t < SECS(1) / 8); m = perdiv(n, now() - t, 23080, 100000); sputs("#C "); { char l[20]; num(l, m, 2); sputs(l); } sputs("\r\n"); if (m > mhz + mhz / 4 && m < mhz * 6) mhz = m, uncached = 1; }
    if (cpukind < 3 || !bt->fast) return; a = cacheread(SECS(1) / 8); b = fastread(bt->fast, SECS(1) / 8); cached = a > b + b / 3 ? 1 : -1;
}
static void t_mem(void) {
    u32 t, n; u8 *f = bt->fast; int k;
    static const char *const nm[4] = { "Chip read", "Copy chip-chip", "Copy fast-chip", "Copy fast-fast" }, *const sl[4] = { 0, 0, "Copy slow-chip", "Copy slow-slow" }; int slow = (u32)f >= 0xc00000 && (u32)f < 0xe00000;
    section("MEMORY"); screen(0, 0, 0, 0, 0); go();
    for (k = 0; k < (f ? 4 : 2); k++) {
        if (k == 3) { result(slow ? sl[k] : nm[k], kbs(mcopy, f, SECS(3), 16), 0, "KB/s"); break; }
        t = now(); n = 0; do { if (k == 0) chipread(work, 4096); else BUFFERED(bcopy32(k == 1 ? work : f, work + 65536, 512)); n += 16; } while (now() - t < SECS(3)); n = per(n, now() - t, 1); if (!k) chipspeed = n * 100 / 2545; result(slow && k > 1 ? sl[k] : nm[k], n, 0, "KB/s");
    }
    if (f) { u32 **p = (u32 **)f, a = 0, b; const char *w = slow ? "Slow read" : "Fast read"; n = fastread(f, SECS(3)); result(w, n, 0, "KB/s");
        result(slow ? "Slow write" : "Fast write", kbs(mfill, f, SECS(3), 64), 0, "KB/s");
        { u32 k, best = 0; for (k = 0; k < 4; k++) {        /* 64 KB from one end to the other and back, in no order a cache could make use of; how they lie in the chips of a card makes a difference: the best of four places */
            u32 at = ((u32)f + 15 & ~15) - (u32)f + k * 37 * 1024; if (at + 65536 > bt->fastsize) break; p = (u32 **)(f + at); a = 0; for (n = 0; n < 4096; n++) { b = (a * 1021 + 1031) & 4095; p[a * 4] = (u32 *)&p[b * 4]; a = b; }
            t = nsec(mchase, (u8 *)p, SECS(1) / 2); if (!best || t < best) best = t; }
          if (best) result(slow ? "Slow memory, random" : "Fast memory, random", best, 0, "ns"); }
        if (bt->fastsize >= 4194304) {      /* the same with 4 MB: more than the second cache of a PiStorm's processor holds. Not in the score */
            result("Fast 4 MB read", kbs(mread4, f, SECS(2), 64), 0, "KB/s");
            result("Fast 4 MB write", kbs(mfill4, f, SECS(2), 64), 0, "KB/s");
            p = (u32 **)f;      /* back to the start: the test before this one left it 111 KB further on, and the chain is exactly as long as the memory. Found and fixed by Origin-m68k */
            for (a = n = 0; n < 65536; n++) { b = (a * 1021 + 1031) & 65535; p[a * 16] = (u32 *)&p[b * 16]; a = b; }
            result("Fast 4 MB random", nsec(mchase4, f, SECS(1)), 0, "ns"); }
        if (is020) { n = cacheread(SECS(2)); result("Data cache read", n, 0, "KB/s"); } }
    n = fastread((u8 *)0xf80000, SECS(2)); result("Kickstart ROM read", n, 0, "KB/s");
    done();
}
static void munpack(u32 n) { while (n--) memat = cpu->unpack(asset(A_PACK), big) >> 6; }
static void t_unpack(void) {
    u32 t, n; section("UNPACK (LZ)"); screen(0, 0, 0, 0, 0); go(); n = timed(munpack, SECS(5), &t); n *= memat; result("Unpack", per(n, t, 10) / 16, 1, "KB/s"); done();
}
static u8 *chunkyscreen(void) { int d = aga ? 8 : 5, s = !aga && is020 ? 3 : 0; depth = d; showplanes(work + s * 8000, 8000); { u32 *p = (u32 *)work; int i; for (i = 0; i < (d + s) * 2000; i++) *p++ = 0; } screen(d, aga ? 0x0211 : 0x5200, aga ? 2 : 0, 0, 0); ramp(); return work + s * 8000; }       /* s: room before it, see showbytes */
static void showbytes(u8 *p);
static void maketexture(void) {
    int x, y; for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) {
        int c = 128 + (SN(x * 16 + (SN(y * 8) >> 9)) >> 9) + (SN(y * 24 + (SN(x * 8) >> 8)) >> 10); const u8 *g = FONT[(u8)"RETRO32 COPPER! "[(x >> 4 & 7) + (y & 64 ? 8 : 0)] - 32];
        if ((y & 63) >= 24 && (y & 63) < 40 && g[((y & 63) - 24) >> 1] >> (7 - ((x & 15) >> 1)) & 1) c = 250; texture[y * 128 + x] = c < 0 ? 0 : c > 255 ? 255 : c;
    }
}
static void t_c2p(void) {
    u32 t, n = 0; int i; u8 *s, *p; section("CHUNKY TO PLANAR 320x200"); maketexture(); p = chunkyscreen(); s = big;
    for (i = 0; i < 71680; i++) s[i] = (i / 320 + (texture[(i / 320 & 127) * 128 + (i % 320 & 127)] >> 1)) & 255;
    if (!aga) for (i = 0; i < 71680; i++) s[i] >>= 3;
    go(); t = now(); do { BUFFERED(cpu->c2p(s + (n % 24) * 320, p, 8000, depth, 64000)); n++; } while (now() - t < SECS(6)); result("C2P 320x200", per(n, now() - t, 100), 2, "fps"); done();
}
static void t_roto(void) {
    u32 t, n = 0; int i; u8 *p; section("TEXTURE MAPPING 320x200"); p = chunkyscreen(); if (!aga) for (i = 0; i < 16384; i++) texture[i] >>= 3;
    go(); t = now(); do {
        u32 a = (now() - t) / (E >> 7); s32 z = 260 + (SN(a * 3) >> 8), c = COS(a * 2) * z >> 7, s = SN(a * 2) * z >> 7;
        cpu->roto(big, texture, -160 * c + 100 * s + (a << 14), -160 * s - 100 * c, c, s, 320, 200); BUFFERED(cpu->c2p(big, p, 8000, depth, 64000)); n++; } while (now() - t < SECS(6)); result("Texture mapping", per(n, now() - t, 100), 2, "fps"); done();
}
/* without an FPU the same picture is worked out as programs had to do it there: every number taken apart, multiplied or added in pieces, and put together again.
   Single precision as in the FPU test, cut off instead of rounded and without infinities, which only makes it faster */
static u32 smul(u32 a, u32 b) {
    u32 s = (a ^ b) & 0x80000000; int e = (int)(a >> 23 & 255) + (int)(b >> 23 & 255) - 126; u32 m; if (!(a & 0x7f800000) || !(b & 0x7f800000)) return 0;
    a = a << 8 | 0x80000000; b = b << 8 | 0x80000000; m = (a >> 16) * (u32)(u16)(b >> 16) + ((a >> 16) * (u32)(u16)b >> 16) + ((b >> 16) * (u32)(u16)a >> 16);
    if (!(m >> 31)) m <<= 1, e--; return e <= 0 ? 0 : s | (u32)e << 23 | (m >> 8 & 0x7fffff);
}
static u32 sadd(u32 a, u32 b) {
    u32 x, y, s; int e, d; if ((a & 0x7fffffff) < (b & 0x7fffffff)) x = a, a = b, b = x; if (!(b & 0x7f800000)) return a;
    e = a >> 23 & 255; d = e - (int)(b >> 23 & 255); if (d > 24) return a; s = a & 0x80000000; x = (a & 0x7fffff | 0x800000) << 6; y = (b & 0x7fffff | 0x800000) << 6 >> d;
    if ((a ^ b) >> 31) { x -= y; if (!x) return 0; while (x < 0x200000) x <<= 8, e -= 8; while (x < 0x20000000) x <<= 1, e--; } else { x += y; if (x >> 30) x >>= 1, e++; }
    return e <= 0 ? 0 : s | (u32)e << 23 | (x >> 6 & 0x7fffff);
}
#define SF(n) sadd(0x4b400000 + (n), 0xcb400000)
static void t_fpu(void) {
    u32 t, n = 0, all = 0, s = 0x3c23d70a; int i, k = 0; u8 *p; section(fpu ? "FPU: MANDELBROT" : "MANDELBROT WITHOUT FPU"); p = chunkyscreen(); go(); t = now();
    if (fpu) { do { fpu_mandel(big, 320, 200, n * 5); if (!aga) for (i = 0; i < 64000; i++) big[i] >>= 3; BUFFERED(cpu->c2p(big, p, 8000, depth, 64000)); n++; } while (now() - t < SECS(6)); result("FPU Mandelbrot", per(n, now() - t, 100), 2, "fps"); done(); return; }
    for (i = 0; i < 16000; i++) ((u32 *)big)[i] = 0;
    do {        /* 8 pixels at a time, all over the picture; what it takes to show them does not count */
        t = now(); do { int u = (u32)k * 3001 % 8000, x = u % 40 * 8, y = u / 40, e = x + 8; u8 *d = big + y * 320 + x; u32 b = sadd(smul(SF(y - 100), s), 0x3e06f694);
            for (; x < e; x++) { u32 a = sadd(smul(SF(x - 160), s), 0xbf3e5c92), p = 0, q = 0; for (i = 0; i < 48; i++) { u32 pp = smul(p, p), qq = smul(q, q); if (sadd(pp, qq) > 0x40800000) break; q = sadd(smul(sadd(p, p), q), b); p = sadd(sadd(pp, qq ^ 0x80000000), a); } *d++ = i == 48 ? 0 : (i * 5 + 8) >> (aga ? 0 : 3); }
            n++; if (++k == 8000) { k = 0; s = smul(s, 0x3f321896); } } while (k && now() - t < SECS(1)); all += now() - t;
        cpu->c2p(big, p, 8000, depth, 64000); } while (all < SECS(6));
    result("FPU Mandelbrot", per(n, all, 1000) / 8000, 3, "fps, without an FPU"); done();
}
/* --- sound */
static void audio(int ch, const s8 *p, u32 len, int period, int vol) { volatile u16 *a = (volatile u16 *)(0xdff0a0 + ch * 16); *(volatile u32 *)a = (u32)p; a[2] = len >> 1; a[3] = period; a[4] = vol; }
static void hush(void) { int i; onframe = 0; W16(0x96) = 15; for (i = 0; i < 4; i++) *(volatile u16 *)(0xdff0a8 + i * 16) = 0; }
static void t_mix(void) {
    static s8 wave[1024]; static u32 pos[16], step[16]; static s16 vol[16]; static const s16 semi[8] = { 262, 330, 392, 494, 523, 659, 784, 988 }; u32 t, n = 0, w = 0; int i; s8 *b = (s8 *)extra; u32 per_ = (E * 5) / 22050, playing = 0;
    section("MIXING 16 VOICES"); screen(0, 0, 0, 0, 0); for (i = 0; i < 1024; i++) wave[i] = (SN(i) >> 9) + (SN(i * 3) >> 10) + (SN(i * 5) >> 11);
    for (i = 0; i < 16; i++) { pos[i] = 0; step[i] = (u32)semi[i & 7] * (i & 8 ? 3047 : 3040); vol[i] = 14; } for (i = 0; i < 65536 / 4; i++) ((u32 *)b)[i] = 0;
    go(); t = now(); do { for (i = 0; i < 16; i++) vol[i] = 6 + (SN(n * 3 + i * 200) >> 12); cpu->mix(b + w, 512, wave, pos, step, vol, 16); w = (w + 512) & 0xffff; n += 512; if (n == 16384 && now() - t < E / 2) { audio(0, b, 65536, per_, 40); audio(1, b, 65536, per_, 40); W16(0x96) = 0x8203; playing = 1; } } while (n & 4095 || now() - t < SECS(3) && !(playing && n >= 65536)); 
    t = now() - t; result("Mixing 16 voices", per(n, t, 1) / 220, 2, "x live"); if (playing) hold(hz); hush(); done();
}
#define FR 576              /* samples for each side from a frame, at half the rate */
#define RING (FR * 32)
static s8 pl[FR] __attribute__((aligned(4))), pr[FR] __attribute__((aligned(4)));
static void playmp3(int low) {      /* 30 seconds of a song, played while it is decoded; what counts is the time the decoder takes */
    u32 u, smp, busy = 0, wr = 0, rd = 0, start = 0, sec = 0, late = 0, i, x; s8 *b = (s8 *)work; int first = 1, k; const u32 rate = low ? 11025 : 22050, period = (E * 5 + rate / 2) / rate, piece = low ? FR / 2 : FR; char l[48], *o;
    u32 skip = bt->songsize ? *(u32 *)bt->song + 4 : 0; u32 frames_ = 0; int whole = bt->songsize > 400000; const u8 *data = bt->song + skip; u32 size = !bt->songsize ? 0 : whole ? bt->songsize - skip : 11000;       /* little memory: only how it begins */ int playing = 0;
    if (!size) return; section(low ? "MP3 IN MONO AT 11 kHz" : "MP3, 128 kbit/s STEREO"); centre(29, "DECODING"); screen(0, 0, 0, 0, 0); go();
    for (;;) {
        if (playing) for (;;) { rd = (now() - start) * 5 / period; if (rd >= wr) { if (!late) late = 1; break; } if (wr - rd <= RING - piece) break; idle(); }
        u = now(); k = (low ? cpu->mp3mono : cpu->mp3)(data, size, first, pl, pr, &smp); first = 0;
        if (smp) { x = wr % RING; for (i = 0; i < piece / 4; i++) { ((u32 *)(b + x))[i] = ((u32 *)pl)[i]; if (!low) ((u32 *)(b + RING + x))[i] = ((u32 *)pr)[i]; } wr += piece; }
        busy += now() - u; frames_++;
        if (!k) { if (playing && whole) break; first = 1; }         /* the end */
        if (!playing && (wr >= RING - piece || busy > SECS(8))) {
            if (busy * 5 / period >= wr) break;                      /* this one cannot do it */
            audio(0, b, RING, period, 64); audio(1, low ? b : b + RING, RING, period, 64); W16(0x96) = 0x8203; start = now(); playing = 1; clearline(29); centre(29, "PLAYING");
        }
        if (playing && rd / rate != sec) { sec = rd / rate; o = put(l, "Playing "); o = num(o, sec, 0); o = put(o, " s   processor busy "); o = num(o, busy / (wr / 100 * period / 5 / 10), 1); put(o, " %"); clearline(29); centre(29, l); if (sec >= (low ? 10 : 30)) break; }
    }
    u = now(); for (i = 0; i < 63; i++) now(); busy -= frames_ * (now() - u) >> 6;       /* the looks at the clock themselves, one for each frame */
    { u32 live = wr / 10 * period / 5 * 10; result(low ? "Mono MP3, 11 kHz" : "MP3 decoding", live / (busy / 1000 ? busy / 1000 : 1), 3, "x live"); if (playing) { result(low ? "Mono MP3 busy" : "MP3 busy, 30 s live", busy / (live / 1000), 1, late ? "% (gaps)" : "%"); } else { centre(30, "too slow here to play it live"); hold(hz * 2); } }
    hush(); done();
}
static void t_mp3(void) { playmp3(0); }
static void t_mono(void) { playmp3(1); }        /* the least a machine has to do for an MP3: can it at all? */
/* --- CDXL: films from memory as a player shows them after the disc has delivered: every plane to its place, colours, sound */
static const struct size { const char *name; u16 w, h; u8 kind; } SZ[] = { { "CDXL 160x96 32 COL", 160, 96, 2 }, { "CDXL 320x200 32 COL", 320, 200, 2 }, { "CDXL 320x240 32 COL", 320, 240, 2 }, { "CDXL 160x96 HAM6", 160, 96, 0 }, { "CDXL 176x144 HAM6", 176, 144, 0 }, { "CDXL 320x136 HAM6", 320, 136, 0 }, { "CDXL 320x200 HAM6", 320, 200, 0 }, { "CDXL 320x240 HAM6", 320, 240, 0 }, { "CDXL 160x96 HAM8", 160, 96, 1 }, { "CDXL 320x136 HAM8", 320, 136, 1 }, { "CDXL 320x200 HAM8", 320, 200, 1 }, { "CDXL 320x240 HAM8", 320, 240, 1 }, { 0 } };
#define FHEAD 64            /* of a chunk of the film: its header and the 16 colours */
/* the same film in five planes, for any Amiga: seven pictures of it, in the memory for everything */
static void film32(const u8 *f, u32 size) {
    u8 *lut = texture; int i, k, x, y, p; u16 sq[32]; const u16 *mid = sq + 15; for (i = 0; i < 31; i++) sq[i] = (i - 15) * (i - 15);
    for (i = 0; i < 4096; i += 16) {     /* the nearest of the 32 colours to each of the 4096 */
        u16 rg[32]; const u16 *b[32]; for (k = 0; k < 32; k++) rg[k] = mid[(PAL32[k] >> 8) - (i >> 8)] + mid[(PAL32[k] >> 4 & 15) - (i >> 4 & 15)], b[k] = mid + (PAL32[k] & 15);
        for (x = 0; x < 16; x++) { u16 d = 9999; const u16 *a = rg, *const *w = b; int best = 0; for (k = 0; k < 32; k++) { u16 q = *a++; const u16 *t = *w++; if (q < d && (q += t[-x]) < d) d = q, best = k; } lut[i + x] = best; } }
    for (i = 0; i < 7; i++) { const u8 *s = f + (i * 9 + 3) / 7 * size + 64; const u16 *pal = (const u16 *)(f + 32); u8 *o = big + i * 9600;
        for (y = 0; y < 96; y++) { u16 c = 0; for (x = 0; x < 20; x++, s++, o++) { u8 a[6]; int out[5], bit; for (p = 0; p < 5; p++) out[p] = 0; for (p = 0; p < 6; p++) a[p] = s[p * 1920];
            { u8 o0 = 0, o1 = 0, o2 = 0, o3 = 0, o4 = 0, a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], a4 = a[4], a5 = a[5];
              for (bit = 0; bit < 8; bit++) { u16 v = 0; if (a5 & 128) v = 32; if (a4 & 128) v |= 16; if (a3 & 128) v |= 8; if (a2 & 128) v |= 4; if (a1 & 128) v |= 2; if (a0 & 128) v |= 1; a0 += a0; a1 += a1; a2 += a2; a3 += a3; a4 += a4; a5 += a5;
                if (v < 16) c = pal[v]; else if (v < 32) c = c & 0xff0 | v & 15; else if (v < 48) c = c & 0x0ff | (v & 15) << 8; else c = c & 0xf0f | (v & 15) << 4;
                { u8 w = lut[c & 0xfff]; o0 += o0; o1 += o1; o2 += o2; o3 += o3; o4 += o4; if (w & 1) o0++; if (w & 2) o1++; if (w & 4) o2++; if (w & 8) o3++; if (w & 16) o4++; } }
              out[0] = o0; out[1] = o1; out[2] = o2; out[3] = o3; out[4] = o4; }
            for (p = 0; p < 5; p++) o[p * 1920] = out[p]; } } }
}
static void filmframe(u8 *d, const u8 *f, u32 size, int ring, u32 n, const struct size *z) {      /* larger ones are put together from several pictures of the small one */
    static const u8 ham8[8] = { 4, 5, 2, 3, 0, 1, 2, 3 }; int p, y, x, planes = z->kind == 2 ? 5 : z->kind ? 8 : 6, head = z->kind == 2 ? 0 : FHEAD, full = z->w / 160, rest = (z->w % 160) >> 4, left = ((320 - z->w) >> 5) * 2, all = z->h > 200, top = ((all ? 256 : 200) - z->h) >> 1; u32 step = all ? 10240 : 8000;
    for (p = 0; p < planes; p++) { int from = z->kind == 1 ? ham8[p] : p; u8 *q = d + p * step + top * 40 + left; int ty = 0, rows;
        for (y = z->h; y > 0; y -= 96, ty += 2, q += 96 * 40) { int t = n + ty; rows = (y > 96 ? 96 : y) - 1;       /* picture by picture, and each in a loop so short that it does not matter where it is in the memory */
            for (x = 0; x < full + (rest != 0); x++, t += 4) { const u8 *s; u8 *o = q + x * 20; int k = rows; while (t >= ring) t -= ring; s = f + t * size + head + from * 1920;
                if (x < full) __asm__ volatile("1: movem.l (%0)+,%%d0-%%d3/%%a0\n movem.l %%d0-%%d3/%%a0,(%1)\n lea 40(%1),%1\n dbf %2,1b" : "+a"(s), "+a"(o), "+d"(k) : : "d0", "d1", "d2", "d3", "a0", "memory", "cc");
                else for (; k >= 0; k--, s += 20, o += 40) { const u16 *a = (const u16 *)s; u16 *b = (u16 *)o; int w; for (w = rest; w; w--) *b++ = *a++; } } }
    }
}
static void t_film(void) {
    const u8 *f = asset(A_FILM); u32 size = (u32)f[2] << 24 | (u32)f[3] << 16 | f[4] << 8 | f[5], t, u, n, busy, bytes, fps, step, other; const u16 *pal = (const u16 *)(f + 32); int ring = as[A_FILM].size / size, i, m, rate; s8 *snd = (s8 *)extra; const struct size *z; char l[48], *o;
    section("CDXL: PREPARING THE FILM"); screen(0, 0, 0, 0, 0); centre(29, "ONE MOMENT"); centre(30, "making a version with 32 colours"); film32(f, size); 
    for (z = SZ; z->name; z++) {
        const u8 *film = f; u32 each = size; int frames_ = ring; if (z->kind == 1 && !aga) break; m = z->kind == 2 ? 5 : z->kind ? 8 : 6; if (z->kind == 2) film = big, each = 9600, frames_ = 7; section(z->name); depth = m; for (i = 0; i < 40000; i++) ((u32 *)work)[i] = 0; for (i = 0; i < 81920 / 4; i++) ((u32 *)extra)[i] = 0;
        { int all = z->h > 200; step = all ? 10240 : 8000; other = all ? 81920 : 64000; showplanes(work, step); if (all) bare(m, z->kind == 2 ? 0x5200 : z->kind ? 0x0a11 : 0x6a00, 0); else screen(m, z->kind == 2 ? 0x5200 : z->kind ? 0x0a11 : 0x6a00, 0, 0, 0); }        /* the large ones need the whole screen */
        if (z->kind == 1) for (i = 0; i < 64; i++) { u16 c = pal[i >> 2]; colour(i, (c >> 8 & 15) * 0x110000UL | (c >> 4 & 15) * 0x1100UL | (c & 15) * 0x11UL); }
        else for (i = 0; i < (z->kind == 2 ? 32 : 16); i++) { u16 c = z->kind == 2 ? PAL32[i] : pal[i]; if (i == 1) ptrs[depth * 4 - 1] = c; else W16(0x180 + i * 2) = c; }
        go(); bytes = 64 + z->w / 8 * z->h * m + 884;
        { int vis = 0, d = 1, was;       /* as fast as it goes. Three screens, so that nothing has to wait and only whole pictures are seen */
          t = now(); n = 0; do { u8 *q = d == 2 ? extra : work + other * d; BUFFERED(filmframe(q, film, each, frames_, n % frames_, z)); n++; if (flipped) { showplanes(q, step); present(); was = vis; vis = d; d = 3 - was - d; } } while ((u = now() - t) < SECS(2)); sync(); }
        fps = per(n, u, 10); result(z->name, fps, 1, "fps"); o = num(l, (bytes >> 4) * (fps > 500 ? 500 : fps) / 640, 0); put(o, fps > 500 ? " KB/s at 50 fps" : " KB/s at that rate"); centre(30, l);
        rate = fps >= 270 ? 25 : fps >= 135 ? 12 : 0; if (!rate) { if (z->h > 200) screen(0, 0, 0, 0, 0); hold(hz); done(); continue; }         /* then with sound at a rate that films have: 25 or 12.5 a second */
        for (i = 0; i < ring; i++) { const u32 *s = (const u32 *)(f + i * size + FHEAD + 11520); int k; for (k = 0; k < 884 / 4; k++) ((u32 *)(snd + i * 884))[k] = s[k]; }
        audio(0, snd, 884 * ring, E * 5 / 11050, 64); audio(1, snd, 884 * ring, E * 5 / 11050, 64); W16(0x96) = 0x8203; t = now(); n = busy = 0;
        do { u8 *d = work + other * (n & 1); sync(); while (now() - t < n * (rate == 25 ? E / 25 : E * 2 / 25)) idle(); u = now(); BUFFERED(filmframe(d, film, each, frames_, n % frames_, z)); busy += now() - u; showplanes(d, step); present(); n++; } while (now() - t < SECS(4));
        u = now() - t; hush(); o = put(l, rate == 25 ? "At 25 fps" : "At 12.5 fps"); o = put(o, ": processor busy "); o = num(o, busy / (u / 100), 0); put(o, " %"); clearline(30); centre(30, l); sputs("#I "); sputs(z->name); sputs(". "); sputs(l); sputs("\r\n"); if (z->h > 200) screen(0, 0, 0, 0, 0); hold(hz); done();
    }
}
/* --- custom chips */
static void t_blit(void) {
    u32 t, n = 0; section("BLITTER COPY"); depth = 4; showplanes(work, 8000); { int i; for (i = 0; i < 16000; i++) ((u32 *)work)[i] = rand32() & rand32(); } screen(4, 0x4200, 0, 0, 0); ramp(); go(); t = now();
    do { bw(); W16(0x40) = 0x09f0 | (n & 15) << 12; W16(0x42) = 0; W32(0x44) = 0xffffffff; W16(0x64) = W16(0x66) = 0; W32(0x50) = (u32)work + (n & 3) * 8000; W32(0x54) = (u32)work + (n + 1 & 3) * 8000 + 40; W16(0x58) = 199 << 6 | 20; n++; } while (now() - t < SECS(5));
    bw(); result("Blitter copy", per(n, now() - t, 796) / 102, 0, "KB/s"); done();
}
static u16 *bobmod(u16 *c) { MOVE(0x108, 120); MOVE(0x10a, 120); return c; }       /* the planes take turns, line by line: one blit does all four */
static void t_bobs(void) {
    u32 t, n = 0, f = 0, last; int i, p, k; u32 *bob = (u32 *)extra, *mask = (u32 *)(extra + 1024); int cnt = 10, cur = 0, had[2] = { 0, 0 }; static u32 where[2][128]; section("BOBS 32x32, 16 COLOURS");
    for (i = 0; i < 32; i++) { u32 m = 0, v[4] = { 0, 0, 0, 0 }; int x; for (x = 0; x < 32; x++) { int dx = x * 2 - 31, dy = i * 2 - 31, r = dx * dx + dy * dy; if (r < 961) { int c = 15 - (((dx + 10) * (dx + 10) + (dy + 12) * (dy + 12)) >> 7); if (c < 1) c = 1; m |= 0x80000000UL >> x; for (p = 0; p < 4; p++) if (c >> p & 1) v[p] |= 0x80000000UL >> x; } }
        for (p = 0; p < 4; p++) bob[i * 4 + p] = v[p], mask[i * 4 + p] = m; }
    depth = 4; for (i = 0; i < 16000; i++) ((u32 *)work)[i] = 0; showplanes(work, 40); screen(4, 0x4200, 0, bobmod, 0); { static const u32 c[3] = { 0x101040, 0x2080ff, 0xffffff }; for (i = 1; i < 16; i++) colour(i, i < 8 ? mixc(c[0], c[1], i * 32) : mixc(c[1], c[2], (i - 8) * 36)); colour(0, 0); } W16(0x96) = 0x8400; go(); t = now(); last = frames;
    do { u8 *s = work + (cur ^= 1) * 32000; u32 *w = where[cur];
        bw(); W32(0x40) = 0x01000000; W16(0x66) = 34; for (i = had[cur]; i; i--) { W32(0x54) = *w++; W16(0x58) = 128 << 6 | 3; bw(); } w = where[cur];
        W32(0x44) = 0xffff0000; W16(0x60) = W16(0x66) = 34; W16(0x62) = W16(0x64) = -2; k = f * 5;
        for (i = 0; i < cnt; i++, k += 23) { int x = 144 + ((s32)SN(k + (k >> 2)) * 136 >> 15), y = 84 + ((s32)SN(k) * 82 >> 15); u32 o = (u32)s + y * 160 + (x >> 4) * 2; u16 sh = (x & 15) << 12;
            *w++ = o; bw(); W16(0x40) = 0x0fca | sh; W16(0x42) = sh; W32(0x4c) = (u32)bob; W32(0x50) = (u32)mask; W32(0x48) = o; W32(0x54) = o; W16(0x58) = 128 << 6 | 3; }
        had[cur] = cnt; bw(); sync(); showplanes(s, 40); present(); sync(); n += cnt; f++; if (frames - last <= 1) { if (cnt < 128) cnt++; } else if (cnt > 4) cnt--; last = frames;       /* as many as one picture has time for */
    } while (now() - t < SECS(6)); W16(0x96) = 0x0400; result("Bobs a second", per(n, now() - t, 1), 0, "/s"); done();
}
static int solid;
static void line(u8 *p, int x1, int y1, int x2, int y2) {      /* for filling: one point a row */
    int dx, dy, oct, t; u8 *first; if (y1 == y2) return; if (y1 > y2) { t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
    dy = y2 - y1; dx = x2 - x1; { int neg = dx < 0, big_, small_; if (neg) dx = -dx; if (dx >= dy) { oct = neg ? 0x14 : 0x10; big_ = dx; small_ = dy; } else { oct = neg ? 0x08 : 0; big_ = dy; small_ = dx; }
        { s16 a = 4 * small_ - 2 * big_; bw(); first = p + y1 * 40 + (x1 >> 3); if (!solid) *first ^= 0x80 >> (x1 & 7);      /* the line takes its first point back: every edge starts a row below its upper corner */
           W16(0x40) = (x1 & 15) << 12 | (solid ? 0x0bca : 0x0b4a); W16(0x42) = (oct) | (a < 0 ? 0x40 : 0) | (solid ? 1 : 3); W16(0x74) = 0x8000; W16(0x72) = 0xffff; W32(0x44) = 0xffffffff; W16(0x60) = W16(0x66) = 40; W16(0x62) = 4 * small_; W16(0x64) = 4 * small_ - 4 * big_; { u32 q = (u32)p + y1 * 40 + (x1 >> 4) * 2; W32(0x48) = q; W32(0x54) = q; } W32(0x50) = (u32)(s32)a; W16(0x58) = (big_ + 1) << 6 | 2; } }
}
static void t_vec(void) {
    static const s8 v[8][3] = { {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1} }; static const u8 fc[6][4] = { {0,1,2,3},{5,4,7,6},{4,0,3,7},{1,5,6,2},{4,5,1,0},{3,2,6,7} };
    u32 t, f = 0; int cur = 0, i, j, k; section("FILLED VECTORS"); depth = 3; for (i = 0; i < 18000; i++) ((u32 *)work)[i] = 0; showplanes(work, 8000); screen(3, 0x3200, 0, 0, 0);
    { static const u32 c[8] = { 0, 0xe03050, 0x30b060, 0xf0c040, 0x3060e0, 0xc050d0, 0x40c0d0, 0xffffff }; for (i = 0; i < 8; i++) colour(i, c[i]); } go(); t = now();
    do { u8 *s = work + (cur = cur == 2 ? 0 : cur + 1) * 24000;     /* one on show, one about to be, one to draw in */
        int a = f * 5, b = f * 7, px[8], py[8], pz[8]; bclear(s, 20, 600);
        for (i = 0; i < 8; i++) { s32 x = v[i][0] * 90, y = v[i][1] * 90, z = v[i][2] * 90, X, Z, Y; X = (x * COS(a) - z * SN(a)) >> 15; Z = (x * SN(a) + z * COS(a)) >> 15; Y = (y * COS(b) - Z * SN(b)) >> 15; Z = (y * SN(b) + Z * COS(b)) >> 15; pz[i] = Z; px[i] = 160 + X * 300 / (Z + 420); py[i] = 100 + Y * 230 / (Z + 420); }
        for (j = 0; j < 6; j++) { const u8 *q = fc[j]; if ((px[q[1]] - px[q[0]]) * (py[q[2]] - py[q[0]]) - (py[q[1]] - py[q[0]]) * (px[q[2]] - px[q[0]]) <= 0) continue; for (i = 0; i < 3; i++) if ((j + 1) >> i & 1) for (k = 0; k < 4; k++) line(s + i * 8000, px[q[k]], py[q[k]], px[q[k + 1 & 3]], py[q[k + 1 & 3]]); }
        bw(); W16(0x40) = 0x09f0; W16(0x42) = 0x0012; W32(0x44) = 0xffffffff; W16(0x64) = W16(0x66) = 0; W32(0x50) = (u32)s + 23998; W32(0x54) = (u32)s + 23998; W16(0x58) = 600 << 6 | 20; bw();
        sync(); showplanes(s, 8000); present(); f++; (void)pz; } while (now() - t < SECS(6)); result("Filled vectors", per(f, now() - t, 10), 1, "fps"); done();
}
/* what is left of the bus while the chips are busy: chip memory read by the processor */
static u32 left(int secs) { u32 t = now(), n = 0; do { chipread(chip + 0x3000, 512); n += 2; } while (now() - t < SECS(secs)); return per(n, now() - t, 1); }
static u16 *heavy(u16 *c) { u16 *d = (u16 *)extra; int y, x; MOVE(0x84, (u32)d >> 16); MOVE(0x86, (u32)d); MOVE(0x8a, 0);
    c = d; lastwait = 300; for (y = 24; y < 222; y++) { if (y == 212) { *c++ = 0xffdf; *c++ = 0xfffe; } *c++ = ((44 + y) & 255) << 8 | 0x39; *c++ = 0xfffe; for (x = 0; x < 40; x++) { int a = SN(x * 14 + y * 5) >> 12, b = SN(x * 9 - y * 7) >> 12, g = SN((x * x + y * y) >> 1) >> 12; MOVE(0x180, (8 + a > 15 ? 15 : 8 + a) << 8 | (8 + g > 15 ? 15 : 8 + g) << 4 | (8 + b > 15 ? 15 : 8 + b)); } }
    MOVE(0x180, 0); return c; }
static void t_copper(void) { u32 v; section("COPPER, 8 PIXEL STEPS"); screen(0, 0, 0, heavy, 0); go(); v = left(5); result("Bus left, Copper", v, 0, "KB/s"); done(); }
static void t_planes(void) {
    u32 v; int i; section(aga ? "8 PLANES, WIDE FETCH" : "4 PLANES, HIRES"); depth = aga ? 8 : 4; for (i = 0; i < 40000; i++) ((u32 *)work)[i] = 0; { int x, y, p; for (p = 0; p < depth; p++) for (y = 0; y < 200; y++) for (x = 0; x < 80; x++) work[p * 16000 + y * 80 + x] = (((x * 8 + y) >> (aga ? 2 : 4)) >> p & 1) ? 255 >> ((x + y) & 3) : 0; }
    showplanes(work, 16000); screen(depth, aga ? 0x8211 : 0xc200, aga, 0, 0); if (aga) for (i = 0; i < 256; i++) colour(i, mixc(0x102060, 0xff80c0, i)); else ramp(); go(); v = left(5); result("Bus left, planes", v, 0, "KB/s"); done();
}
static u16 *sprlist(u16 *c) { int i; for (i = 0; i < 8; i++) { u32 a = (u32)extra + i * 2048; MOVE(0x120 + i * 4, a >> 16); MOVE(0x122 + i * 4, a); } return c; }
static void t_sprites(void) {
    u32 t, n = 0, f; int i, k, y; section("SPRITES: 8 x 11"); depth = 1; for (i = 0; i < 2000; i++) ((u32 *)work)[i] = 0; showplanes(work, 8000);
    for (i = 0; i < 8; i++) { u16 *p = (u16 *)(extra + i * 2048); for (k = 0; k < 11; k++) { *p++ = 0; *p++ = 0; for (y = 0; y < 16; y++) { int w = y < 8 ? y : 15 - y; u16 m = (0xffff << (8 - w)) & (0xffff >> (8 - w)) & 0xffff; *p++ = m; *p++ = (m & 0x0ff0) ^ (y & 1 ? 0x0240 : 0); } } *p++ = 0; *p = 0; }
    /* the pointers are needed before line 24: put into the list in the blank */
    screen(1, 0x1200, 0, 0, 0); { u16 *c = cop; while (*c != 0x120) c += 2; sprlist(c); } for (i = 16; i < 32; i++) if (i & 3) W16(0x180 + i * 2) = (0x333 * (i & 3) + (i >> 2 & 3) * 0x310) & 0xfff; W16(0x96) = 0x8020; go(); t = now(); f = 0;
    do { for (i = 0; i < 8; i++) { u16 *p = (u16 *)(extra + i * 2048); for (k = 0; k < 11; k++, p += 34) { int x = 128 + 152 + (SN(f * 6 + k * 70 + i * 128) * 150 >> 15), v = 70 + k * 18, e = v + 16; p[0] = (v & 255) << 8 | x >> 1; p[1] = (e & 255) << 8 | (v >> 8) << 2 | (e >> 8) << 1 | (x & 1); } } f++; chipread(chip + 0x3000, 512); n += 2; { u32 z = frames; while (frames == z) { chipread(chip + 0x3000, 512); n += 2; } } } while (now() - t < SECS(5));
    result("Bus left, sprites", per(n, now() - t, 1), 0, "KB/s"); W16(0x96) = 0x20; { u32 z = frames; while (frames == z) ; } for (i = 0; i < 8; i++) W32(0x144 + i * 8) = 0; done();
}
static void t_idle(void) { u32 v; section("NOTHING AT ALL"); screen(0, 0, 0, 0, 0); v = left(1); result("Bus left, no load", v, 0, "KB/s"); clearline(29); centre(29, "asleep for 3 seconds (for emulators)"); go(); hold(hz * 3); done(); }

#include "scene.c"
#define REF3D { 243, 205, 173, 202, 89 }
#include "three.c"
#include "scene3d.c"
#include "burn.c"
#include "trace.c"

/* ===== particles ===== */
static struct part *P;
static void place(struct part *p, int i, int n, int shape) {
    s32 x, y, z; int a, b; u32 r = rand32();
    switch (shape) {
    case 0: y = 14000 - (s32)(28000UL * (u32)i / n); a = i * 391; b = 0; { s32 q = 14000L * 14000 - y * y; s32 s = 7000; int k; for (k = 0; k < 10; k++) s = (s + q / (s ? s : 1)) >> 1; x = s * COS(a) >> 15; z = s * SN(a) >> 15; } break;      /* a ball */
    case 1: a = i * 13; b = r; x = 10500 + (4200L * COS(b) >> 15); z = x * SN(a) >> 15; y = 4200L * SN(b) >> 15; x = x * COS(a) >> 15; break;      /* a ring */
    case 2: a = r & 3; b = (r >> 4) & 1023; { s32 d = 1200 + ((s32)b * 15); a = a * 256 + (b >> 1) + ((r >> 14 & 63) - 32); x = d * COS(a) >> 15; z = d * SN(a) >> 15; y = ((s32)(r >> 8 & 2047) - 1024) * (1100 - b) >> 9; } break;      /* a galaxy */
    case 3: a = i * 4; y = 15000 - (s32)(30000UL * (u32)i / n); a = (y >> 4) + (i & 1) * 512; b = i % 9; if (b < 5) { x = 7000L * COS(a) >> 15; z = 7000L * SN(a) >> 15; } else { s32 q = ((s32)(r & 1023) - 512) * 13; a = ((y >> 11) << 7) ; x = q * COS(a) >> 15; z = q * SN(a) >> 15; y = (y >> 11) << 11; } break;      /* two strands with rungs */
    case 4: x = (s32)(r % 21001) - 10500; y = (s32)(rand32() % 21001) - 10500; z = r & 0x100000 ? 10500 : -10500; a = i % 3; if (a == 1) { s32 t = x; x = z; z = t; } else if (a == 2) { s32 t = y; y = z; z = t; } if (i & 1) { s32 *e = a == 0 ? &x : &y; *e = *e > 0 ? 10500 : -10500; } break;       /* a cube with bright edges */
    case 5: x = (s32)(r % 32001) - 16000; z = (s32)(rand32() % 32001) - 16000; { s32 d = (x < 0 ? -x : x) + (z < 0 ? -z : z); y = (5000L * COS((x * x + z * z) / 262144) >> 15) + 1500 - d / 16; } break;      /* waves */
    default: { static const char w[] = "AMIGA"; int c, u, v, k = 40; do { r = rand32(); c = r % 40; v = r >> 12 & 7; u = c & 7; } while (!(FONT[(u8)w[c >> 3] - 32][v] >> (7 - u) & 1) && k--); x = (c - 20) * 780 + (r >> 4 & 511) + (s32)(rand32() & 255); y = (v - 4) * 1500 + (s32)(rand32() % 1400); z = (s32)(rand32() % 4000) - 2000; }      /* the name of it all */
    }
    p->tx = x; p->ty = y; p->tz = z;
}
static void ppal(int hue) {      /* the newest picture is the brightest, older ones glow on */
    int i, n = depth > 5 ? 255 : (1 << depth) - 1, k; u32 h[3]; static const u32 hues[8][2] = { {0x40c0ff, 0x4020c0}, {0xffb030, 0xc02060}, {0xff70e0, 0x5030e0}, {0x60ff90, 0x1060a0}, {0xff6040, 0x702090}, {0x50f0f0, 0x2040d0}, {0xffe060, 0xd03020}, {0xff3828, 0xb08020} };
    h[0] = 0xffffff; h[1] = hues[hue & 7][0]; h[2] = hues[hue & 7][1];
    for (i = 1; i <= n; i++) { u32 c; int more = 0, q = i; for (k = 0; !(i >> k & 1); k++) ; q &= q - 1; while (q) { more++; q &= q - 1; }
        { int d = k * 512 / (depth - 1); c = d < 256 ? mixc(mixc(h[0], h[1], 90 + d / 2), h[1], d) : mixc(h[1], mixc(h[2], 0, 110), d - 256); } if (more) c = mixc(c, 0xffffff, more * 14); colour(i, c); }
    colour(0, 0);
}
static void t_parts(void) {
    static const u16 count[] = { 50, 100, 200, 350, 500, 750, 1000, 1500, 2000, 3000, 4000, 6000, 8000, 12000, 16000, 24000, 32000, 43000, 0 }; int run, i, n, had = 0, planes = aga ? 8 : 5, shape = 0, slot = 0; u32 best = 0, rate = 0, spin = 0; char l[60], old[60], *o;
    old[0] = 0; section("PARTICLES IN 3D"); for (i = 0; i < 512; i++) rec[i] = 65536L * 255 / (i - 256 + 620) / 64; depth = planes;
    for (i = 0; i < 9; i++) bclear(work + i * 8000, 20, 200); for (i = 0; i < planes; i++) shown[i] = (u32)work + i * 8000; bw(); screen(planes, planes == 8 ? 0x0211 : 0x5200, 0, 0, 0); go();
    P = (struct part *)big; { u32 room = PMAX; if (bt->fastsize / sizeof(struct part) > room) P = (struct part *)bt->fast, room = bt->fastsize / sizeof(struct part);     /* the more memory, the more of them */
    for (run = 0; (n = count[run]) && n <= room; run++, shape++) {
        u32 t, f = 0, fps = 0; int known = 0; struct part *p = P; shape %= 7; 
        for (i = 0; i < n; i++, p++) { place(p, i, n, shape); if (i >= had) { int a = rand32(), b = rand32(); p->x = COS(a) / 2; p->y = SN(b) / 3; p->z = SN(a) / 2; } } had = n;
        ppal(shape); o = num(l, n, 0); put(o, " PARTICLES"); clearline(29); clearline(30); centre(29, l); centre(30, old);        /* what the last lot came to stays below */ t = now();
        for (;;) {
            u8 *d = work + slot * 8000; bclear(d, 20, 200); spin += 5; bw(); { int tilt = shape == 6 ? SN(spin / 2) >> 10 : (SN(spin / 3) >> 7) + 40, a = shape == 6 ? SN(spin) >> 8 : spin; s16 turn[4] = { SN(a), COS(a), SN(tilt), COS(tilt) };      /* the name faces us */ BUFFERED(particles(P, n, d, rec, turn, f < 110)); }
            sync(); for (i = planes - 1; i > 0; i--) shown[i] = shown[i - 1]; shown[0] = (u32)d; present(); sync(); slot = slot == planes ? 0 : slot + 1; f++;      /* one plane is always free to draw in */
            if (known) { if (now() - t > SECS(3) / 2) break; continue; } if (now() - t < SECS(3)) continue;
            t = now() - t; known = 1; fps = per(f, t, 10); o = num(l, n, 0); o = put(o, " PARTICLES  "); o = num(o, fps, 1); put(o, " FPS"); put(old, l); clearline(29); centre(29, l); rate = per(f * n, t, 1); if (rate / hz > best) best = rate / hz; t = now();     /* measured: it goes on for a while, so that this can be read */
        }
        if (fps < 150) break;
    } }
    { result("Particles a second", rate, 0, "/s"); result(hz == 50 ? "Particles at 50 fps" : "Particles at 60 fps", best, 0, ""); done(); }
}
/* ===== the pages of results ===== */
static char *machine(char *o) {
    static const char *const c[] = { "68000", "68010", "68020", "68030", "68040", "68060" }; u32 a = (u32)_image;
    o = put(o, c[cpukind]); if (fpu) o = put(o, "+FPU"); o = put(o, aga ? "  AGA" : W16(4) & 0x2000 ? "  ECS" : "  OCS"); o = put(o, hz == 50 ? "  PAL" : "  NTSC");
    o = put(o, "  code in "); return put(o, a < 0x200000 ? "chip" : a >= 0xc00000 && a < 0xe00000 ? "slow" : "fast");
}
#define A500MARK 26
#include "page.c"
#include "demo.c"
#ifndef PARTDEMO
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "menu.c"
#pragma GCC pop_options
#endif
#define BARFONT FONT
#include "bar.h"
void ciaget(void), ciaput(void), retake(void);
#ifdef PARTDEMO
void ciaget(void) { CIAA(13) = 0x7f; CIAB(13) = 0x7f; } void ciaput(void) { }
#endif
void retake(void) { W16(0x9e) = 0x00ff; W16(0x32) = 368; ciaget(); timer(); W16(0x9c) = 0x7fff; W16(0x9c) = 0x7fff; W16(0x96) = 0x83c0; W16(0x9a) = 0xc020; }      /* the machine is ours again: glue.s, borrow */
static int starting = 1;      /* the loader's progress screen is still there */
static void step(int p, const char *t) { barpercent(chip + BARPLANE, p); bartext(chip + BARPLANE, BARLINE1, 1, t); }
#ifndef PARTDEMO
/* A real A500+ stopped because interrupts went to address 0, or to Exec's alert for interrupts that do not exist ($810000FF). A 68000 asks for the number of its vector, and on an
   Amiga the last 16 bytes of the Kickstart ROM answer: $18 to $1f. That one read $00 or $ff now and then. So every vector that is not used leads to one place, which goes on to the
   right one for the level of the interrupt, and counts. A 68000 has 24 address bits but keeps 32 in its program counter: the 8 others say which vector it was. Vector 0 is address 0:
   what is there works both as an address and as a bra.w to the same place. 68000 only: the others are not asked, or take the number from elsewhere */
extern u32 strays, straybad, straywas, irqwas; extern u8 straylist[8]; extern void stray(void);
__asm__(".text\n.globl stray\nstray: subq.l #4,%sp\n movem.l %d0-%d2/%a0,-(%sp)\n bsr.w 1f\n1: move.l (%sp)+,%d2\n rol.l #8,%d2\n move %sr,%d0\n lsr.w #6,%d0\n and.w #0x1c,%d0\n beq.s 4f\n"
        " move.l strays,%d1\n addq.l #1,strays\n and.w #7,%d1\n lea straylist,%a0\n move.b %d2,(%a0,%d1.w)\n lea 0x60.w,%a0\n add.w %d0,%a0\n move.l (%a0),%d1\n cmp.w #12,%d0\n bne.s 2f\n move.l irqwas,%d0\n beq.s 2f\n cmp.l %d0,%d1\n beq.s 2f\n"
        " addq.l #1,straybad\n move.l %d1,straywas\n move.l %d0,(%a0)\n move.l %d0,%d1\n2: move.l %d1,16(%sp)\n movem.l (%sp)+,%d0-%d2/%a0\n rts\n4: movem.l (%sp)+,%d0-%d2/%a0\n addq.l #4,%sp\n illegal\n"
        " .bss\n.balign 4\n.globl strays,straybad,straywas,irqwas,straylist\nstrays: .space 4\nstraybad: .space 4\nstraywas: .space 4\nirqwas: .space 4\nstraylist: .space 8\n.text\n");
/* 0: the system gets its vectors back, to save a file. Those that lead to its alert stay ours, or the same fault would stop it halfway through writing */
static void lowtrap(int on) {
    static u32 had[193]; volatile u32 *z = (volatile u32 *)0x100; volatile u16 *c = (volatile u16 *)z; int i; if (cpukind) return; __asm__("" : "+a"(z)); __asm__("" : "+a"(c)); z -= 64; __asm__("" : "+a"(z));
    if (!on) { u32 e = had[191]; irqwas = 0; z[0] = had[192]; for (i = 64; i < 256; i++) if (i < 67 || had[i - 64] != e || e < 0xf80000 || e >= 0x1000000) z[i] = had[i - 64]; return; }
    for (i = 64; i < 256; i++) had[i - 64] = z[i]; had[192] = z[0]; irqwas = z[27];
    for (i = 12; i < 256; i++) if ((i < 24 || i > 31) && (i < 64 || i > 66)) z[i] = (u32)stray | (u32)i << 24;
    c[0] = c[1] = 0x4e71; c[2] = 0x4ef9; c[3] = (u32)stray >> 16; c[4] = (u32)stray; z[0] = 0x60000100;      /* (the code is where 64 to 66 were) */
}
static char *straytext(char *o) {       /* 80 characters at most: a line of the screen */
    u32 i; o = put(o, "INTERRUPTS THAT WENT ASTRAY: "); o = num(o, strays, 0); if (!strays) return o;
    if (straybad) { o = put(o, " $6C WAS "); hex(o, straywas); o += 9; } o = put(o, " NUMBER"); for (i = 0; i < strays && i < (straybad ? 5 : 8); i++) { *o++ = ' '; o = num(o, straylist[i], 0); } return o;
}
#endif
/* a fault of the processor: which, and where (counted from the start of the program). The 68000 puts more on the stack for the first two kinds */
void crash(u32 kind, u16 *f) {
    extern u8 _start[]; u32 pc, i; u16 *g = f; if (kind < 4 && !cpukind) f += 4; pc = *(u32 *)(f + 1) - (u32)_start; (void)g; (void)i;
    { char l[40], *o; hex(put(l, "#CRASH at "), pc); sputs(l); sputs("\r\n"); if (starting) { o = barput(l, "FAULT AT "); hex(o, pc); bartext(chip + BARPLANE, BARLINE2, 1, l); for (;;) ; } }
#ifdef DEBUGDISK
    { extern u32 faultregs[16]; char l[100], *o; u32 c = codechanged(); for (i = 24 * TW; i < 56 * TW; i++) text[i] = 0;
      o = put(l, "FAULT "); o = num(o, kind, 0); o = put(o, " AT "); hex(o, pc); o = put(o + 9, " PROGRAM "); hex(o, (u32)_start); o = put(o + 9, " SR "); hex(o, f[0]); o = put(o + 9, " ");
      if (f != g) { o = put(o, "ADDRESS "); hex(o, *(u32 *)(g + 1)); o = put(o + 9, " "); hex(o, (u32)g[0] << 16 | g[3]); } else for (i = 3; i < 7; i += 2) { hex(o, *(u32 *)(f + i)); o = put(o + 9, " "); } small(2, 24, l); sputs(l); sputs("\r\n");
      for (kind = 0; kind < 2; kind++) { o = put(l, kind ? "A " : "D "); for (i = 0; i < 8; i++) { hex(o, faultregs[kind * 8 + i]); o += 9; } small(0, 32 + kind * 8, l); sputs(l); sputs("\r\n"); }
      o = put(l, c ? "THE PROGRAM IN MEMORY HAS CHANGED, AT " : "The program in memory is as it was loaded. RetroBench32 " VERSION); if (c) { hex(o, c - 1); o = put(o + 9, " (1 KB)"); } if (!cpukind) { o = put(l + 60, "  $6C: "); hex(o, *(volatile u32 *)({ u32 v = 0x6c; __asm__("" : "+a"(v)); v; })); for (i = 0; i < 60; i++) if (!l[i]) l[i] = ' '; } small(0, 48, l); sputs(l); sputs("\r\n"); }
#else
    { char l[40]; hex(put(l, "CRASH AT "), pc); clearline(29); clearline(30); centre(29, l); }
#endif
    for (;;) W16(0x180) = 0xf00;
}
int main(struct boot *b) {
    u32 v; char l[60]; bt = b; chip = b->chip; text = chip; work = chip + WORK; extra = chip + EXTRA; as = (const struct asset *)b->assets;
    cop = (u16 *)(chip + 0x2800);
    W16(0x9a) = 0x7fff; W16(0x9c) = 0x7fff; W16(0x9c) = 0x7fff; W16(0x96) = 0x7fff; W16(0x9e) = 0x00ff; W16(0x32) = 368; ciaget();
    aga = (W16(0x7c) & 0xff) == 0xf8 && (b->attn & 2); v = W16(4) >> 8 & 0x7f; if (v >= 0x20) W16(0x1dc) = v & 0x10 ? 0 : 0x20; hz = v & 0x10 ? 60 : 50; E = hz == 50 ? 709379UL : 715909UL;
    is020 = b->attn >> 1 & 1; cpukind = b->attn & 0x80 ? 5 : b->attn & 8 ? 4 : b->attn & 4 ? 3 : b->attn & 2 ? 2 : b->attn & 1; cpu = is020 ? &cpu_20 : &cpu_00; fpu = is020 && (b->attn & 0x70);
    { u32 *d = (u32 *)text; for (v = 0; v < TW * TH / 4; v++) d[v] = 0; } step(98, "TIMING THE PROCESSOR"); LOWTRAP(1); timer(); W16(0x96) = 0x83c0; W16(0x9a) = 0xc020; __asm__ volatile("move.w #0x2000,%sr");
#ifdef PARTDEMO
    starting = 0; datacache(); if (cpukind == 3) look();        /* is it fast enough to mix the music? */
    for (v = 1;; v = 0) if (options(v)) demo();
#endif
#ifndef PARTDEMO
#ifdef DEBUGDISK
    codechanged();
#endif
    sputs("\r\n#M RetroBench32 " VERSION KIND ": "); machine(l); sputs(l); sputs("\r\n"); datacache(); look(); { extern u32 emu68(void); if (cpukind == 4 && !known.on && emu68()) known.on = ON_PISTORM; } step(99, "LISTING WHAT IS IN THIS AMIGA");
    if (b->loadlines) result("Floppy, sequential", (b->loadbytes >> 6) * hz * 10 / 16 / b->loadlines, 1, "KB/s"); if (b->hdspeed) result("Hard disk read", b->hdspeed, 0, "KB/s"); report(); step(100, "READY"); starting = 0;
#ifndef DEBUGDISK
    if (!(CIAA(0) & 0x80)) { if (options(0)) demo(); }        /* fire held down: straight to it */
#endif
    menu();
#endif
}
