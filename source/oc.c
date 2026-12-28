/* SPDX-License-Identifier: GPL-3.0-or-later
   The processor speed of TerribleFire cards. Included by menu.c.
   What is written, and how, follows cpuspeed and cardcontrol.c of github.com/terriblefire/tftools (S. J. Leary, GPL-2.0): the step is written to 0x48 of the
   card's own board again and again, with interrupts off, until the clock has settled; 0x44 shows what is set. Product 131 (TF360, TF1260) wants a phase in
   the upper half as well. Product 148 (TF4060) has steps of its own and shares its flash memory with a Raspberry Pi, which is kept away meanwhile.
   Product 130 is a TF1260 or TF360 with the firmware before that. It goes the way of the cpuspeed that came with it (tftools of 17 December 2021): the same
   two registers, phases of its own in two bits, written once, then 30000 reads of a CIA with interrupts off. Older still, 129: cpuspeed sets nothing there.
   Only while the system is gone: nothing is written to a drive any more then. A reset brings the card back to 50 MHz. */
struct step { u16 mhz10; u8 phase; };
static const struct step TFLOW[] = { { 500, 2 }, { 583, 3 }, { 600, 3 }, { 625, 3 }, { 667, 4 }, { 750, 0 }, { 781, 1 }, { 800, 0 }, { 833, 0 }, { 938, 1 }, { 1000, 0 } },
    TFOLD[] = { { 500, 2 }, { 583, 1 }, { 600, 2 }, { 625, 2 }, { 667, 3 }, { 750, 1 }, { 781, 1 }, { 800, 2 }, { 833, 2 }, { 938, 1 }, { 1000, 1 } },
    TFHIGH[] = { { 500 }, { 531 }, { 625 }, { 656 }, { 688 }, { 750 }, { 781 }, { 813 }, { 875 }, { 906 }, { 938 }, { 969 }, { 1000 } }, *STEP;
static int STEPS, tfproduct, tfold; static volatile u8 *tfcard;        /* the board of any TerribleFire card; the clock can be set if there are STEPS */
#include "b/tficon.h"
static void tficon(int x, int y) { int i, k; for (i = 0; i < 28; i++) for (k = 0; k < 48; k++) { int c = TFICON[i][k >> 4] >> (30 - (k & 15) * 2) & 3; if (c) box(x + k, y + i, 1, 1, c == 1 ? HOT : c == 2 ? GOLD : 0); } }
static void tffind(void) {
    int i; tfcard = 0; STEPS = tfold = 0; for (i = 0; i < known.boards; i++) if (known.board[i].maker == 5080) { int p = known.board[i].product; tfproduct = p; tfold = p == 129; tfcard = (volatile u8 *)known.board[i].addr; if (cpukind < 3 || !tfcard || (u32)tfcard >= 0x1000000) continue;
        if (p == 131 || p == 130) STEP = p == 131 ? TFLOW : TFOLD, STEPS = 11; else if (p == 148 && cpukind == 5) STEP = TFHIGH, STEPS = 13; if (STEPS) return; }
}
static void flush(void) { if (cpukind > 3) __asm__ volatile("nop\n\t.word 0xf4f8\n\tnop" : : : "memory"); else __asm__ volatile(".word 0x4e7a,0x0002\n\tor.w #0x0808,%%d0\n\t.word 0x4e7b,0x0002" : : : "d0", "cc", "memory"); }        /* cpusha bc; 68030: both caches cleared */
static int tfnow(void) { flush(); return tfcard[0x44] & (tfproduct <= 131 ? 15 : 31); }
static void ciawait(u32 n) { volatile u8 *a = (volatile u8 *)0xbfe001; while (n--) (void)*a; }          /* 1.4 microseconds each, whatever the processor does */
static char *mhzname(char *o, int i) { if (i >= STEPS) return put(o, "unknown"); o = num(o, STEP[i].mhz10, 1); return put(o, " MHz"); }
static void tfset(int step) {
    static const u16 nothing[2] __attribute__((aligned(4))) = { 0x4e73, 0x4e71 }; volatile u8 *r = tfcard + 0x48, *spi = tfcard + 0x54; u32 n = 240000, was; u8 v = step, held = 0; u16 sr; u32 *vbr;
    if (tfproduct == 130) v |= (STEP[step].phase & 3) << 4; else if (tfproduct == 131) v |= (STEP[step].phase & 7) << 4; else { held = *spi & 0x7f; *spi = held & ~1; ciawait(14300); }
    __asm__ volatile("move.w %%sr,%0\n\tor.w #0x700,%%sr" : "=d"(sr) : : "cc", "memory"); __asm__ volatile(".word 0x4e7a,0x0801\n\tmove.l %%d0,%0" : "=a"(vbr) : : "d0", "cc");
    was = vbr[2]; vbr[2] = (u32)nothing; flush();         /* a bus error while the clock changes does not matter */
    if (tfproduct == 130) { *r = v; ciawait(30000); } else
    __asm__ volatile(".balign 16\n1:\tmove.b %2,(%1)\n\tsubq.l #1,%0\n\tbne.s 1b" : "+d"(n) : "a"(r), "d"(v) : "cc", "memory");
    vbr[2] = was; flush(); __asm__ volatile("move.w %0,%%sr" : : "d"(sr) : "cc", "memory");
    if (tfproduct > 131) { ciawait(71500); *spi = held; }
}
/* the stability test: work whose result is known, so that a processor that is only a little wrong is noticed too */
static u32 sums(void) {
    u32 h = 1, i, n = cpu->unpack(asset(A_PACK), big) >> 2, a = 12345; for (i = 0; i < n; i++) h = (h << 1 | h >> 31) ^ ((u32 *)big)[i];
    for (i = 0; i < 20000; i++) { a = a * 69069 + 1; h += (u16)a * (u16)(a >> 16); h ^= (u32)(u16)(a >> 3) * 1000 / ((u16)i + 1); }
    if (fpu) { fpu_mandel(big, 320, 100, 60); for (i = 0; i < 8000; i++) h = (h << 1 | h >> 31) ^ ((u32 *)big)[i]; } return h;
}
static int memory(void) {       /* another 64 KB of the fast memory each time, and 32 KB of chip memory */
    static u32 seed, at; u32 a, k, size = bt->fast ? bt->fastsize : 0; int p; at += 65536; if (at + 65536 > size) at = 0;
    for (p = size ? 0 : 1; p < 2; p++) { u32 *q = p ? (u32 *)(work + 122880) : (u32 *)(bt->fast + at); const u32 n = p ? 8192 : 16384; seed += 0x9e3779b9; a = seed; for (k = 0; k < n; k++) a = a * 69069 + 1, q[k] = a ^ (u32)(q + k); flush(); a = seed; for (k = 0; k < n; k++) { a = a * 69069 + 1; if (((volatile u32 *)q)[k] != (a ^ (u32)(q + k))) return 0; } } return 1;
}
static const char *stable(u32 right_, int secs) {       /* 0: all was right */
    u32 t = now(), d; box(240, 212, 384, 8, EDGE); box(242, 213, 380, 6, PANEL);
    do { if (sums() != right_) return "WRONG RESULT: back to 50 MHz."; if (!memory()) return "MEMORY ERROR: back to 50 MHz."; if (input() & I_BACK) return "Stopped: back to 50 MHz."; d = (now() - t) / (E / 100) * 380 / (secs * 100); box(242, 213, d > 380 ? 380 : d, 6, GOLD); } while (now() - t < SECS(secs)); return 0;
}
static void saying(const char *a) { box(240, 200, 384, 9, PANEL); txt(240, 200, a, INK); }
static const char *climb(int to) {      /* step by step, each tested before the next */
    int i = tfnow(); char l[60], *o; const char *bad; u32 right_; saying("Testing at the present speed ..."); right_ = sums(); if ((bad = stable(right_, 3))) { tfset(0); return bad; } if (i >= STEPS) i = 0;
    txt(240, 223, "If it freezes it is too fast: switch off and on", SOFT);
    while (i != to) { i = to > i ? i + 1 : to; if (tfproduct <= 131 && (i == 5 || i == 6) && i != to) continue;      /* the card's own speedtest leaves these two out */
        o = put(l, i == to ? "Stability test at " : "On the way: "); o = mhzname(o, i); put(o, " ..."); saying(l); sputs("#O set "); mhzname(l, i); sputs(l); sputs("\r\n"); { u32 f = frames; while (frames - f < 10) ; }
        tfset(i); if (tfnow() != i) { tfset(0); return "The card did not take it: back to 50 MHz."; } if ((bad = stable(right_, i == to && i ? 20 : 3))) { tfset(0); return bad; } }
    return i ? "STABLE for 20 seconds. Now RUN ALL TESTS." : "Back at 50 MHz.";
}
static void forget(void) {      /* what was measured at the other speed */
    int i, k; for (i = k = 0; i < nr; i++) if ((R[i].name[0] == 'F' && R[i].name[2] == 'o') || (R[i].name[0] == 'H' && R[i].name[1] == 'a')) R[k++] = R[i]; nr = k;
    dhrys = mips = mflops = chipspeed = mark3d = raysps = pathsps = burnfps = 0; for (i = 0; i < 5; i++) fps3d[i] = 0;
}
static int warned(void) {       /* a click says yes, ESC no */
    static const char *const say[] = { "We are not responsible for a \"Terrible Fire\" on", "your TerribleFire card!", "", "Make sure that you have enough cooling and that", "you know what you are doing.", "", "A processor that gets too hot can be damaged for", "good. That is your own risk." }; int i, e;
    header("RetroBench32"); panel(80, 60, 480, 136, "WARNING: OVERCLOCKING"); tficon(494, 110); for (i = 0; i < 8; i++) txt(96, 84 + i * 11, say[i], i < 2 ? HOT : INK); txt(96, 180, "CLICK, FIRE: I UNDERSTAND", GOLD); right(544, 180, "ESC: NO, GO BACK", GOLD); pagelist(1); released();
    for (;;) { u32 f = frames; while (frames == f) ; e = input(); if (e & (I_GO | I_BACK)) break; } released(); return !(e & I_BACK);
}
static void tfupgrade(void) {
    static const char *const say[] = { "This card reports itself as product 129: with very", "old firmware. TerribleFire's own speed tool", "says about it:", "", "  Card firmware is out of date. Upgrade.", "", "", "Nothing is set on this card, it stays as it is.", "Newer firmware also reads its memory faster." }; int i;
    header("RetroBench32"); panel(80, 60, 480, 136, "TERRIBLEFIRE: OLD FIRMWARE"); tficon(500, 76); for (i = 0; i < 9; i++) txt(96, 80 + i * 11, say[i], i == 4 || i == 5 ? GOLD : INK); right(544, 183, "CLICK, FIRE, ESC: MENU", GOLD); pagelist(1); released(); sputs("#O old\r\n");
    for (;;) { u32 f = frames; while (frames == f) ; if (input() & (I_GO | I_BACK)) break; } released();
}
static void tfspeed(void) {
    if (tfold) { tfupgrade(); return; }
    int at = tfnow(), i, e, yes = 0; char l[60], *o; const char *say = 0; if (at >= STEPS) at = 0;
    for (;;) {
        header("RetroBench32"); panel(8, 34, 200, 202, "PROCESSOR SPEED"); panel(224, 34, 408, 202, "TERRIBLEFIRE CARD: PLEASE READ");
        txt(240, 54, "This runs the processor faster than it was sold", INK);
        txt(240, 64, "for. At your own risk: it gets hotter, needs a", INK);
        txt(240, 74, "cooler, and not every one can do it.", INK);
        txt(240, 89, "Every step on the way up is tested first, then", SOFT);
        txt(240, 99, "20 seconds at the speed you chose. A mistake", SOFT);
        txt(240, 109, "takes it back to 50 MHz, and so does a reset.", SOFT);
        txt(240, 124, "Your drives are safe, nothing is written to them", SOFT);
        txt(240, 134, "from here on.", SOFT);
        o = put(l, "Set now:  "); i = tfnow(); mhzname(o, i); txt(240, 168, l, GOLD); o = put(l, "Measured: "); o = num(o, mhz, 2); put(o, " MHz"); txt(240, 179, l, GOLD); if (say) txt(240, 200, say, INK);
        txt(24, 243, "UP, DOWN: CHOOSE", INK); right(616, 243, "CLICK, FIRE: SET   ESC: MENU", INK);
#define ROW2(i) (box(16, 53 + (i) * 14 - (STEPS > 11 ? (i) * 3 : 0), 184, 11, (i) == at ? EDGE : PANEL), mhzname(l, i), txt(32, 55 + (i) * 14 - (STEPS > 11 ? (i) * 3 : 0), l, (i) == at ? INK : SOFT))
        for (i = 0; i < STEPS; i++) ROW2(i); pagelist(1); released(); if (yes == 1) { yes = 2; goto set; }
        for (;;) { u32 f = frames; while (frames == f) ; e = input(); i = at; if (e & I_UP) at = at ? at - 1 : STEPS - 1; if (e & I_DOWN) at = at == STEPS - 1 ? 0 : at + 1; if (i != at) { int k = i; ROW2(k); ROW2(at); } if (e & (I_GO | I_BACK)) break; }
        if (!(e & I_GO)) break; if (at && !yes) { yes = warned(); continue; }
set:
        say = climb(at); forget(); at = tfnow(); if (at >= STEPS) at = 0;
        overclocked = tfnow() > 0; look(); nhw = 0; report(); sputs("#O "); sputs(say); sputs("\r\n");
    }
    released();
}
