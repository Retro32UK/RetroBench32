/* SPDX-License-Identifier: GPL-3.0-or-later
   The second part of the loader. The boot block has put it into chip memory; it gets everything else from the disk and shows how far it is:
   a number, what it is doing, and a bar that particles fly to. If something goes wrong it says what. No address in here may be absolute
   (gcc -mpcrel): nobody relocates it. */
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16; typedef unsigned long u32; typedef long s32;
#include "b/barfont.h"
#include "bar.h"
#define W16(r) (*(volatile u16 *)(0xdff000 + (r)))
#define W32(r) (*(volatile u32 *)(0xdff000 + (r)))
struct boot { u8 *chip, *assets, *fast; u32 fastsize, attn, loadlines, loadbytes; u8 *main; u32 songsize, freechip, freefast, chipok; u8 *song; u32 hdspeed; const char *hdname; u32 hosted; int (*all)(int, s32); };
struct io { u32 succ, pred; u8 type, pri; char *nm; u32 port; u16 len; u32 device, unit; u16 command; u8 flags; s8 error; u32 actual, length; void *data; u32 offset; } __attribute__((packed, aligned(2)));
struct server { u32 succ, pred; u8 type, pri; const char *name; void *data; void *code; } __attribute__((packed, aligned(2)));
extern void unpack_(const u8 *from, u8 *to); extern void frame_(void);
static u32 exec; static struct boot *bt; static struct io *disk; static u8 *plane; static struct server server;
static s32 call(int off, u32 d0_, u32 d1_, void *a0_, void *a1_) {
    register u32 d0 __asm__("d0") = d0_; register u32 d1 __asm__("d1") = d1_; register void *a0 __asm__("a0") = a0_; register void *a1 __asm__("a1") = a1_; register void *a2 __asm__("a2") = (void *)(exec + off);
    __asm__ volatile("move.l %%a6,-(%%sp)\n move.l %5,%%a6\n jsr (%4)\n move.l (%%sp)+,%%a6" : "+d"(d0), "+d"(d1), "+a"(a0), "+a"(a1) : "a"(a2), "d"(exec) : "memory", "cc"); return d0;
}
/* --- the particles: the title is made of them, then the bar (256 x 16, half of its points are set when it is full). Two rings of them turn around
   the number, and where the bar grows there are sparks. A 68000 has fewer of all: loading comes first */
#define DOTS 2048
#define POOL 200
#define RING 144
#define SPARKS 100
#define LIFE 28
#define BARX 32
#define BARY 140
#define TITLEY 34
static struct fly { s16 x, y, dx, dy; u8 k, big; } fly[POOL]; static struct spark { s16 x, y, dx, dy, k; } spark[SPARKS]; static u16 old[POOL + RING + SPARKS]; static u8 oldbit[POOL + RING + SPARKS];      /* two by two points each */ static s16 olds;
static volatile s16 target, still; static s16 pool, ring, sparks, settled, sent, born, letter, dot, titled, letters, turn; static u16 seed; static volatile u16 shown; static u16 row[256]; static s16 wave[256];
static u16 rnd(void) { seed = seed * 25173 + 13849; return seed >> 3 ^ seed << 5; }
static void place(int i, s16 *x, s16 *y) { s16 c = i >> 3; *x = BARX + c; *y = BARY + (((i & 7) * 7 + c * 5) & 15); }
static int titledot(s16 *x, s16 *y) {       /* the next point of the title, 0 after the last */
    const char *t = TITLE; for (; letter < letters; letter++, dot = 0) { const u8 *f = BARFONT[(u8)t[letter] - 32]; for (; dot < 64; ) { s16 d = dot++, yy = d & 7, xx = d >> 3; if (f[yy] >> (7 - xx) & 1) { *x = ((40 - letters * 2) >> 1) * 8 + letter * 16 + xx * 2; *y = TITLEY + yy * 2; return 1; } } } return 0;
}
static void pair(s16 x, s16 y) { u8 *p = plane + row[y] + (x >> 3), b = 0xc0 >> (x & 7); p[0] |= b; p[40] |= b; }
static void settle(void) { s16 x, y; place(settled++, &x, &y); plane[row[y] + (x >> 3)] |= 0x80 >> (x & 7); }
static void light(s16 x, s16 y) { u16 at; u8 bit; if ((u16)x >= 320 || (u16)y >= 255) return; at = row[y] + (x >> 3); bit = 0xc0 >> (x & 7); plane[10240 + at] |= bit; plane[10280 + at] |= bit; old[olds] = at; oldbit[olds++] = bit; }
static void dark(void) { u8 *p = plane + 10240; while (olds) olds--, p[old[olds]] &= ~oldbit[olds], p[old[olds] + 40] &= ~oldbit[olds]; }
void frame(void) {              /* 50 times a second, called by the system */
    s16 i, tip; if (still) return; W32(0x80) = (u32)bt->chip + BARCOP; W16(0x96) = 0x0020; shown++; if (!(bt->attn & 2) && shown & 1) return; dark();
    for (i = 0; i < pool; i++) { struct fly *f = fly + i;
        if (!f->k) { if (i % 3 && !titled && (titled = !titledot(&f->x, &f->y), !titled)) f->big = 1; else if (sent < target && ((shown + i) & 1) == 0) { place(sent++, &f->x, &f->y); f->big = 0; } else continue; f->dx = (s16)(rnd() & 511) - 256; f->dy = (s16)(rnd() & 255) - (f->big ? 40 : 128); f->k = LIFE; }
        if (!(bt->attn & 2)) f->k--; if (!--f->k) { if (f->big) pair(f->x, f->y); else if (settled < sent) settle(); continue; }
        { s16 a = f->k * f->k * 21 >> 6, s = f->k * (LIFE - f->k); light(f->x + ((s32)f->dx * a >> 8) + ((s32)f->dy * s >> 8), f->y + ((s32)f->dy * a >> 8) - ((s32)f->dx * s >> 9)); } }
    /* the bar may not be behind the number: more than the air can hold go straight to their places */
    if (target - sent > pool * 2) { for (i = 0; i < 40 && sent < target; i++) sent++; } { s16 air = 0; for (i = 0; i < pool; i++) air += fly[i].k && !fly[i].big; for (i = 0; i < 48 && settled + air < sent; i++) settle(); }
    turn += 2; for (i = 0; i < ring; i++) { s16 half = i & 1, a = (half ? turn : -turn) + (s16)((u16)(i * 256) / (u16)ring), c = wave[(a + 64) & 255], n = wave[a & 255]; light(160 + (c * 13 >> 4), 95 + (half ? (n * 4 + c * 3) >> 4 : (n * 4 - c * 3) >> 4)); }
    tip = settled >> 3; for (i = 0; i < sparks; i++) { struct spark *q = spark + i; if (q->k <= 0) { if (settled < 16 || settled >= DOTS - 8 || (i ^ shown) & 3) continue; q->x = (BARX + tip) << 4; q->y = (BARY + 2 + (rnd() & 7)) << 4; q->dx = (s16)(rnd() & 63) - 24; q->dy = -(s16)(rnd() & 63) - 8; q->k = 20 + (rnd() & 15); } q->k--; q->x += q->dx; q->y += q->dy; q->dy += 4; light(q->x >> 4, q->y >> 4); }
}
static int percent, gone; static char what[41];
void stage(int p, const char *t) {       /* also when the system is gone: then nobody else draws */
    percent = p; target = (s32)p * DOTS / 100; barpercent(plane, p); if (t) { bartext(plane, BARLINE1, 1, t); barput(what, t); }
    if (gone) { s16 i; dark(); for (i = 0; i < POOL; i++) fly[i].k = 0; while (settled < target) settle(); sent = settled; if (!titled) { s16 x, y; bartext(plane, TITLEY, 2, TITLE); while (titledot(&x, &y)) ; titled = 1; } }
}
static void stop(const char *t, const char *more) { char l[60], *o = barput(l, "STOPPED AT "); o = barnum(o, percent); barput(o, "%"); still = 1; bartext(plane, 126 - 6, 1, l); bartext(plane, BARLINE1, 1, t); bartext(plane, BARLINE2, 1, more); bartext(plane, BARLINE2 + 14, 1, what); for (;;) { W32(0x80) = (u32)bt->chip + BARCOP; } }
void fault(int n) { char l[40]; barnum(barput(l, "PROCESSOR FAULT "), n); stop(l, "WHILE THE MACHINE WAS BEING SET UP"); }
static void screen(void) {
    u16 *c = (u16 *)(bt->chip + BARCOP); int i; static const u16 key[16] = { 0x36c, 0x48d, 0x59e, 0x6ae, 0x7bf, 0x8bf, 0x9af, 0xa9f, 0xa8f, 0xb7e, 0xc6d, 0xc5c, 0xb4b, 0xa3a, 0x929, 0x818 };
#define MV(r, v) *c++ = r, *c++ = v
    { s16 c = 0, v = 0; c = 0; (void)v; for (i = 0; i < 256; i++) { s16 k = i & 127, w = (s16)(k * (128 - k)) >> 5; row[i] = i * 40; wave[i] = i & 128 ? -w : w; } (void)c; }      /* two parabolas: round enough */
    MV(0x8e, 0x2c81); MV(0x90, 0x2cc1); MV(0x92, 0x38); MV(0x94, 0xd0); MV(0x102, 0); MV(0x104, 0); MV(0x108, 0); MV(0x10a, 0); MV(0x1fc, 0); MV(0x106, 0x0c00); MV(0x10c, 0x11); for (i = 0; i < 8; i++) { MV(0x142 + i * 8, 0); }
    MV(0xe0, (u32)plane >> 16); MV(0xe2, (u32)plane); MV(0xe4, (u32)(plane + 10240) >> 16); MV(0xe6, (u32)(plane + 10240)); MV(0x180, 0x103); MV(0x182, 0xfff); MV(0x184, 0x7cf); MV(0x186, 0xfff); MV(0x100, 0x2200);
    for (i = 0; i < 16; i++) {      /* particles and background change their colours on the way down, the title shines */
        static const u16 fire[16] = { 0x6cf, 0x5df, 0x4ef, 0x5ff, 0x4ef, 0x6cf, 0x8af, 0xa8f, 0xc7f, 0xe6d, 0xf7a, 0xfa6, 0xfd4, 0xfb3, 0xf82, 0xf52 }, back[16] = { 0x002, 0x003, 0x003, 0x103, 0x104, 0x104, 0x204, 0x204, 0x205, 0x205, 0x204, 0x204, 0x204, 0x103, 0x103, 0x002 }; int y = 20 + i * 14;
        if (y >= BARY - 5 && y < BARY + 26) continue; MV((0x2c + y > 255 ? 255 : 0x2c + y) << 8 | 7, 0xfffe); MV(0x180, back[i]); MV(0x184, fire[i]); if (i < 3) MV(0x182, i == 0 ? 0xdff : i == 1 ? 0x7df : 0xfff);
        if (i == 7) { MV((0x2c + BARY - 5) << 8 | 7, 0xfffe); MV(0x184, 0xfe8); MV(0x182, 0x46a); for (i = 0; i < 16; i++) { MV((0x2c + BARY + i) << 8 | 7, 0xfffe); MV(0x182, key[i]); } MV((0x2c + BARY + 18) << 8 | 7, 0xfffe); MV(0x182, 0x46a); MV((0x2c + BARY + 24) << 8 | 7, 0xfffe); MV(0x182, 0xbcd); i = 10; } }
    *c++ = 0xffff; *c++ = 0xfffe;
    for (i = 0; i < 34; i++) plane[row[BARY - 4] + 3 + i] = plane[row[BARY + 19] + 3 + i] = 255; for (i = BARY - 4; i < BARY + 20; i++) plane[row[i] + 3] |= 0x80, plane[row[i] + 36] |= 1;
    bartext(plane, 54, 1, "VERSION " VERSION); while (TITLE[letters]) letters++; bartext(plane, 232, 1, "KARL @ RETRO32   RETRO32.COM"); W32(0x80) = (u32)bt->chip + BARCOP; W16(0x88) = 0; W16(0x96) = 0x0020; W16(0x96) = 0x8380;
}
/* --- the loading */
static u32 largest(u32 kind) { return call(-216, 0, kind | 0x20000, 0, 0); }
static u8 *want(u32 bytes, const char *t) { u32 p = call(-198, bytes + 16, 0x10000, 0, 0); char l[60], *o; if (p) return (u8 *)((p + 7) & ~7UL); o = barnum(l, (bytes + 1023) >> 10); o = barput(o, " KB NEEDED, LARGEST PIECE "); o = barnum(o, largest(0) >> 10); barput(o, " KB"); stop(t, l); return 0; }
static u32 total, had;
#define SECOND 0x38200         /* two pieces of chip memory in turn: the drive fills one while the other is copied */
#ifdef HOSTED
extern s32 hostread(void *to, u32 n); extern void hostclose(void), quiet(void); extern int all(int, s32);
static void fetch(u8 *to, u32 from, u32 n) { while (n) { u32 i, k = n < CHUNK ? n : CHUNK, *a = (u32 *)bt->chip, *b = (u32 *)to; if (hostread(bt->chip, k) != k) stop("THE FILE CANNOT BE READ", "PLEASE RESTART"); for (i = k >> 2; i; i--) *b++ = *a++; to += k; n -= k; had += k; { int p = 1 + had * 88 / total; if (p != percent) stage(p, 0); } } }
#else
static void ask(u8 *buf, u32 from, u32 n) { disk->command = 2; disk->flags = 0; disk->length = n; disk->data = buf; disk->offset = from; call(-462, 0, 0, 0, disk); }
static void fetch(u8 *to, u32 from, u32 n) {        /* by way of chip memory: older Kickstarts load nowhere else */
    int w = 0; u32 k = n < CHUNK ? n : CHUNK; ask(bt->chip, from, k);
    while (n) { u32 i, *a = (u32 *)(bt->chip + (w ? SECOND : 0)), *b = (u32 *)to, more; int again = 0; call(-474, 0, 0, 0, disk);
        while (disk->error) { s8 e = disk->error; u32 t = (from + disk->actual) / 5632; if (++again == 4) { char l[60], *o = barput(l, "TRACK "); o = barnum(o, t >> 1); o = barput(o, t & 1 ? ", LOWER SIDE" : ", UPPER SIDE"); o = barput(o, ", ERROR "); barnum(o, (u8)e); stop("THE DISK CANNOT BE READ", l); }
            disk->command = 5; call(-456, 0, 0, 0, disk); ask((u8 *)a, from, k); call(-474, 0, 0, 0, disk); }
        n -= k; from += k; more = n < CHUNK ? n : CHUNK; w ^= 1; if (more) ask(bt->chip + (w ? SECOND : 0), from, more);
        for (i = k >> 2; i; i--) *b++ = *a++; to += k; had += k; k = more; { int p = 1 + had * 88 / total; if (p != percent) stage(p, 0); } }
}
#endif
static u32 lines(void) { u32 a = *(volatile u8 *)0xbfea01, b = *(volatile u8 *)0xbfe901, c = *(volatile u8 *)0xbfe801; return a << 16 | b << 8 | c; }
void load(struct boot *b, u32 sys, struct io *own) {
    u32 n, at = BOOTLOAD, t; bt = b; exec = sys; disk = own; plane = b->chip + BARPLANE; seed = 4711; if (b->attn & 4) pool = POOL, ring = RING, sparks = SPARKS; else if (b->attn & 2) pool = 80, ring = 64, sparks = 32; else pool = 24, ring = 14, sparks = 6; screen(); stage(0, "LOOKING FOR MEMORY");
    server.type = 2; server.pri = -20; server.name = "RetroBench32"; server.code = (void *)frame_; call(-168, 5, 0, 0, &server);
    b->main = want(MAINSIZE, "NOT ENOUGH MEMORY FOR THE PROGRAM"); b->assets = want(ASSETSIZE, "NOT ENOUGH MEMORY FOR THE DATA");
    for (n = SONGSIZE; n; n = n == SONGLESS ? 0 : SONGLESS) if ((t = call(-198, n + 8, 0x10000, 0, 0))) { b->song = (u8 *)((t + 7) & ~7UL); break; } b->songsize = n;       /* 30 seconds of music, or only the tune and how it begins, or none */
    for (n = (u32)call(-216, 0, 0x20004, 0, 0) >= 0xc00000 ? 4194304 : 2097152; n >= 65536; n >>= 1) if ((t = call(-198, n, 4, 0, 0))) { b->fast = (u8 *)t; b->fastsize = n; break; }      /* memory that is not chip memory, if there is any */
    total = MAINLOAD + ASSETSIZE + b->songsize;
    stage(1, "LOADING THE PROGRAM"); fetch(b->main + MAINSIZE - MAINLOAD, at, MAINLOAD); at += MAINLOAD;
    stage(percent, "UNPACKING THE PROGRAM"); unpack_(b->main + MAINSIZE - MAINLOAD, b->main);       /* in one piece of memory: what is unpacked never catches up with what is still to be read (build.py looks) */
    stage(percent, "LOADING THE DATA"); t = lines(); fetch(b->assets, at, ASSETSIZE); at += ASSETSIZE; b->loadlines = (lines() - t) & 0xffffff; b->loadbytes = ASSETSIZE;     /* long enough to time the drive */
    if (b->songsize) { stage(percent, "LOADING THE MUSIC"); fetch(b->song, at, b->songsize); } 
#ifdef HOSTED
    b->loadlines = 0; b->hosted = 1; b->all = all; hostclose();
#else
    disk->command = 9; disk->length = 0; call(-456, 0, 0, 0, disk);
#endif
    stage(90, "PREPARING THE PROGRAM"); { u8 *p = b->main; u16 *r = (u16 *)(p + IMAGESIZE); u16 d; while ((d = *r++)) { p += d; if (d != 0xfffe) *(u32 *)p += (u32)b->main; } { u32 *z = (u32 *)(b->main + IMAGESIZE); for (n = (MAINSIZE - IMAGESIZE) / 4; n; n--) *z++ = 0; } }
    if (*(u16 *)(sys + 20) >= 37) call(-636, 0, 0, 0, 0);
#ifdef HD
    stage(92, "LOOKING AT CARDS AND DRIVES"); for (n = shown; (u16)(shown - n) < 2; ) ; still = 1; ((void (*)(struct boot *, u32, struct io *))(b->main + 4))(b, sys, own); W32(0x80) = (u32)b->chip + BARCOP; still = 0;
#endif
#ifdef HOSTED
    stage(93, "THE DRIVES FINISH WRITING"); quiet();
#endif
    stage(94, "SWITCHING THE SYSTEM OFF"); for (n = shown; (u16)(shown - n) < 12; ) ; call(-174, 5, 0, 0, &server); gone = 1; stage(94, 0);
}
