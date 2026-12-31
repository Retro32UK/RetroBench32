/* SPDX-License-Identifier: GPL-3.0-or-later
   Only in the debug version (python3 build.py debug), in the place of the particle demo: for when a figure does not look right. It measures the measuring itself,
   and lists what the program knows about the machine. Included by menu.c. Everything ends up on pages, on the serial port (#G) and in the saved file.
   The first page is an experiment proposed by Origin-m68k: does looking at the clock after every 50 rounds slow the Dhrystones 2.1 down on a PiStorm? */
char dbg[5200], *dend = dbg; static u16 dpage[12]; static u8 dlast[12]; static int dpages, dlines; static u32 arm;
static void dtext(const char *s) { const char *p = s; if (dlines == 21) { dlast[dpages - 1] = 21; if (dpages < 12) { dpage[dpages++] = dend - dbg; dlines = 0; } else return; } while (*p) p++; if (dend + (p - s) + 2 > dbg + sizeof dbg) return; sputs("#G "); sputs(s); sputs("\r\n"); dend = put(put(dend, s), "\n"); dlast[dpages - 1] = ++dlines; }
static void dhead(void) { if (dpages < 12) { dpage[dpages++] = dend - dbg; dlines = 0; } }
static char *dcol(char *l, char *o, int n) { while (o - l < n) *o++ = ' '; *o = 0; return o; }
static void dval(const char *n, u32 v, int dec, const char *unit) { char l[100], *o = dcol(l, put(l, n), 34); o = num(o, v, dec); o = put(o, " "); put(o, unit); dtext(l); }
static void dhex(const char *n, u32 v) { char l[100]; hex(dcol(l, put(l, n), 34), v); dtext(l); }
static void doing(const char *s) { clearline(29); clearline(30); centre(29, s); }
static int dstop(void) { return !(W16(0x16) & 0x400) || (ikeys | khit) & I_BACK; }
static u32 armnow(void) { u32 v; __asm__ volatile(".word 0x4e7a,0x00e1\n\tmove.l %%d0,%0" : "=d"(v) : : "d0", "cc"); return v; }     /* the counter of the ARM processor, which Emu68 shows as a control register: no bus in the way */
static u32 perarm(u32 n, u32 t) { u32 e = E, v; E = arm; v = per(n, t, 1); E = e; return v; }
/* quiet, 1: as Disable() of exec does it, with the switch in the custom chips; 2: the processor refuses them, and they stay waiting */
static u16 calm(void) { u16 sr; __asm__ volatile("move.w %%sr,%0\n\tor.w #0x700,%%sr" : "=d"(sr) : : "cc", "memory"); return sr; }
static void uncalm(u16 sr) { __asm__ volatile("move.w %0,%%sr" : : "d"(sr) : "cc", "memory"); }
/* three seconds of Dhrystones 2.1, so many rounds between two looks at the clock; quiet: nothing interrupts them */
static u32 rounds(u32 some, int quiet) {
    char l[100], *o; u32 t, a = 0, n = 0, looks = 0, r, in = 0; u16 sr;
    o = num(l, some, 0); put(o, " ROUNDS AT A TIME"); doing(l); dhry21_init(); dhry21(some > 5000 ? 5000 : some);       /* an emulator that translates has seen it by now */
    if (arm) a = armnow(); t = now();
    if (quiet) { u32 u, b = 0; do { if (quiet == 1) W16(0x9a) = 0x4000; else sr = calm(); if (arm) a = armnow(); u = now(); dhry21(some); in += now() - u; if (arm) b += armnow() - a; if (quiet == 1) W16(0x9a) = 0xc000; else uncalm(sr); n += some; looks++; } while (now() - t < SECS(3)); t = in; a = b; }     /* only what lies inside counts, as in xSysInfo */
    else { do { dhry21(some); n += some; looks++; } while (now() - t < SECS(3)); t = now() - t; }
    if (arm && !quiet) a = armnow() - a; r = per(n, t, 1);
    o = num(l, some, 0); o = put(o, quiet == 1 ? " a time, Disable()" : quiet ? " a time, SR at level 7" : " a time"); o = dcol(l, o, 34); o = num(o, r, 0); o = put(o, " a second"); o = dcol(l, o, 54); o = num(o, looks, 0); o = put(o, " batches"); dtext(l);
    if (arm) { o = put(l, "   by the clock of the ARM"); o = dcol(l, o, 34); o = num(o, perarm(n, a), 0); put(o, " a second"); dtext(l); }
    return r;
}
static void ddhry(void) {
    static const u32 some[5] = { 10, 50, 500, 5000, 50000 }; u32 r = 0, few = 0; int i; char l[60]; dhead(); dtext("DHRYSTONES 2.1: THREE SECONDS, IN BATCHES"); dtext("Until 1.22 the disk took 50 rounds at a time (68000: 10)."); { u32 t, m; dhry21_init(); m = timed(dhry21, SECS(3), &t); r = per(m, t, 1); dval("The disk now, 50 ms and more", r, 0, "a second"); r = 0; }
    for (i = is020; i < 5 && !dstop(); i++) {
        if (r && some[i] / r >= 10) { put(num(l, some[i], 0), " a time: left out, too slow for it"); dtext(l); continue; }
        r = rounds(some[i], 0); if (!few) few = r; }
    if (dstop() || !r) return; { u32 n = r * 3 / 40; if (r > 0x50000000) n = r / 14; if (!n) n = 1; dtext(""); dtext("As xSysInfo, 75 ms. It uses Disable():"); r = rounds(n, 0); if (dstop()) return; rounds(n, 2); if (dstop()) return; r = rounds(n, 1); }
    dtext(""); { u32 a = few, b = r; while (b > 4000000) a >>= 1, b >>= 1; if (b) dval("The old way shows", a * 1000 / b, 1, "% of the last figure"); }
}
/* what does a look at the clock cost, and does the clock go right? */
static u32 rawnow(void) { u8 a, b, c, d; do { a = CIAA(7); b = CIAA(6); c = CIAA(5); d = CIAA(4); } while (a != CIAA(7) || b != CIAA(6) || c != CIAA(5)); return ~((u32)a << 24 | (u32)b << 16 | (u32)c << 8 | d); }
static u32 nanos(u32 ticks, u32 n) { return ticks * (1000000000UL / E) / n; }        /* n: 2000 and more */
static void dclock(void) {
    u32 t, u, i, back = 0, far = 0, f; dhead(); dtext("THE CLOCK (TIMERS OF CIA A)"); doing("THE CLOCK");
    t = now(); for (i = 0; i < 2000; i++) now(); dval("One look at the clock", nanos(now() - t, 2000), 0, "ns");
    t = now(); for (i = 0; i < 1000; i++) { (void)CIAA(4); (void)CIAA(4); } dval("One read of a CIA", nanos(now() - t, 2000), 0, "ns");
    t = now(); for (i = 0; i < 1000; i++) { (void)W16(6); (void)W16(6); } dval("One read of a custom chip", nanos(now() - t, 2000), 0, "ns");
    for (t = rawnow(), i = 0; i < 40000; i++) { u = rawnow(); if ((s32)(u - t) < 0) back++; else if (u - t > E / 50) far++; t = u; } dval("Times it went back, of 40000", back, 0, ""); dval("Times it jumped by over 20 ms", far, 0, "");
    f = frames; while (frames == f) ; t = now(); f = frames; while (frames - f < 100) ; t = now() - t; dval(hz == 50 ? "Pictures a second (PAL: 49.92)" : "Pictures a second (NTSC: 59.83)", per(100, t, 1000), 3, "by this clock");
    if (arm) { dval("The ARM's counter runs at", arm, 0, "Hz"); u = armnow(); t = now(); while (now() - t < SECS(2)) ; t = now() - t; u = armnow() - u; dval(hz == 50 ? "This clock (PAL: 709379)" : "This clock (NTSC: 715909)", perarm(t, u), 0, "Hz, by the ARM"); }
    else dtext("No second clock to compare with: only Emu68 has one");
}
/* the memory figures as they were until 1.22, with a look at the clock after every piece, and as they are now */
static u32 often(void (*f)(u32), u8 *p, u32 kb) { u32 t, n = 0; if (dstop()) return 0; mem_ = p; memat = 0; t = now(); do f(1), n++; while (now() - t < SECS(1)); return per(n, now() - t, kb); }
static void mread1(u32 n) { while (n--) chipread(mem_, 4096); }
static void dtwo(const char *n, u32 a, void (*f)(u32), u32 kb) { char l[100], *o; u32 t, m; if (dstop()) return; m = timed(f, SECS(2), &t); m = per(m, t, kb); o = dcol(l, put(l, n), 22); o = num(o, a, 0); o = dcol(l, o, 38); o = num(o, m, 0); o = dcol(l, o, 54); while (m > 4000000) a >>= 1, m >>= 1; if (m) { o = num(o, a * 1000 / m, 1); put(o, " %"); } dtext(l); }
static void dmem(void) {
    dhead(); dtext("MEMORY, KB/s: MANY LOOKS AT THE CLOCK (UNTIL 1.22), AND FEW (NOW)"); dtext("                      until 1.22      now             it showed"); doing("MEMORY");
    dtwo("Chip read", often(mread1, work, 16), mread1, 16);
    if (bt->fast && bt->fastsize >= 65536) { static const struct { const char *n; void (*f)(u32); u32 kb; } M[] = { { "Fast read", mread, 128 }, { "Fast write", mfill, 64 }, { "Copy fast-fast", mcopy, 16 }, { "Data cache read", mhot, 64 }, { "Fast 4 MB read", mread4, 64 }, { "Fast 4 MB write", mfill4, 64 } }; int i;
        for (i = 0; i < 4 + 2 * (bt->fastsize >= 4194304); i++) if (i != 3 || is020) dtwo(M[i].n, often(M[i].f, bt->fast, M[i].kb), M[i].f, M[i].kb); }
    dtwo("Kickstart ROM read", often(mread, (u8 *)0xf80000, 128), mread, 128); { u32 k; if (dstop()) return; munpack(1); k = memat >> 4; dtwo("Unpack", often(munpack, 0, k), munpack, k); }
}
/* the same thing eight times: a steady machine gives the same figure */
static void dsteady(void) {
    static const char *const nm[3] = { "Clock", "Dhrystones (SysInfo)", "Chip read" }, *const un[3] = { "MHz", "a second", "KB/s" }; static const u16 cyc[6] = { 818, 818, 208, 208, 103, 101 }; int k, i; char l[100], *o; dtext(""); dtext("THE SAME EIGHT TIMES: LOWEST, HIGHEST"); doing("IS IT STEADY?");
    for (k = 0; k < 3; k++) { u32 lo = ~0u, hi = 0; for (i = 0; i < 8 && !dstop(); i++) { u32 t, n, v; if (k == 2) mem_ = work; n = timed(k == 0 ? adds : k == 1 ? dhry : mread1, E / 2, &t); if (k == 2) n *= 16; v = k ? per(n, t, 1) : perdiv(n, t, cyc[cpukind], 10000); if (v < lo) lo = v; if (v > hi) hi = v; }
        if (!hi) return; o = dcol(l, put(l, nm[k]), 22); o = num(o, lo, k ? 0 : 2); o = dcol(l, o, 38); o = num(o, hi, k ? 0 : 2); o = put(o, " "); put(o, un[k]); dtext(l); }
}
/* the Kickstart ROM: is it read the same every time, and rightly? */
static void romtest(void) {
    u32 size = *(volatile u32 *)0xffffec, bad = 0, wrong = 0, s, n, i, seen = 0, t; const u32 *p; char l[90], *o; volatile u16 *v = (volatile u16 *)0xfffff0; static u16 is[8]; dtext(""); dtext("THE KICKSTART ROM"); doing("KICKSTART ROM");
    if (size != 0x40000 && size != 0x80000) { dtext("No size in it that is known: left out"); return; }
    for (n = 0, t = now(); n < 64 && now() - t < SECS(12) && !dstop(); n++) { for (s = 0, p = (const u32 *)(0x1000000 - size), i = size >> 4; i; i--) { u32 a = *p++; if ((s += a) < a) s++; a = *p++; if ((s += a) < a) s++; a = *p++; if ((s += a) < a) s++; a = *p++; if ((s += a) < a) s++; } if (s != 0xffffffffUL) bad++; }
    o = put(l, "Its checksum, looked at "); o = num(o, n, 0); o = put(o, " times: wrong "); num(o, bad, 0); dtext(l);
    for (i = 0; i < 8; i++) is[i] = v[i];
    for (n = 0, t = now(); now() - t < SECS(5) && !dstop(); ) { int k; for (k = 0; k < 500; k++) for (i = 0; i < 8; i++) { u16 a = v[i]; if (a != (i ? 0x18 + i : is[0])) wrong++, seen = i << 16 | a; } n += 500; }
    o = put(l, "The numbers of the interrupts in it, "); o = num(o, n, 0); o = put(o, " times: wrong "); o = num(o, wrong, 0); if (wrong) { o = put(o, ", the last "); hex(o, seen); } dtext(l);
}
static void dmachine(void) {
    int i; u32 v; char l[100], *o; dhead(); dtext("WHAT THE PROGRAM KNOWS ABOUT THE MACHINE"); 
    o = put(dcol(l, put(l, "Machine"), 34), ""); machine(o); dtext(l); o = put(dcol(l, put(l, "Runs on"), 34), known.on ? onname() : "nothing gave an emulator away"); dtext(l); if (known.host[0]) { o = put(dcol(l, put(l, "Host"), 34), known.host); dtext(l); }
    dhex("AttnFlags", bt->attn); dhex("VPOSR", W16(4)); dhex("LISAID", W16(0x7c)); if (is020) dhex("CACR", cacr(0, 0)); if (cpukind == 5) dhex("PCR", pcr());
    if (cpukind) { __asm__ volatile(".word 0x4e7a,0x0801\n\tmove.l %%d0,%0" : "=d"(v) : : "d0", "cc"); dhex("VBR", v); }
    dhex("Program at", (u32)_image); dhex("Chip memory for the tests at", (u32)chip); dhex("Fast memory for the tests at", (u32)bt->fast); dval("  of that", bt->fastsize >> 10, 0, "KB");
    dval("Free chip memory at the start", bt->freechip >> 10, 0, "KB"); dval("Free other memory at the start", bt->freefast >> 10, 0, "KB"); { char *q = dcol(l, put(l, "exec.library"), 34); q = num(q, known.execver, 0); q = put(q, "."); num(q, known.execrev, 0); dtext(l); }
    if (!cpukind) { straytext(l); dtext(l); }
    dtext(cached > 0 ? "Data cache: works" : cached < 0 ? "Data cache: no effect was seen" : "Data cache: not asked"); if (uncached) dtext("The instruction cache does not seem to work"); if (cpukind > 3 && !bt->chipok) dtext("The MMU decides what is cached (bt->chipok is 0)");
    dhead(); dtext("MEMORY AS EXEC LISTS IT"); for (i = 0; i < known.mems; i++) { struct mem *m = &known.mem[i]; hex(l, m->lower); o = put(l + 9, " to "); hex(o, m->upper); o = put(o + 9, "  attributes "); hex(o, m->attr); o = put(o + 9, "  free "); o = num(o, m->free >> 10, 0); put(o, " KB"); dtext(l); }
    dtext(""); dtext("CARDS: MAKER, PRODUCT, TYPE, ADDRESS, SIZE"); for (i = 0; i < known.boards; i++) { struct board *b = &known.board[i]; o = num(l, b->maker, 0); o = dcol(l, put(o, ":"), 0); o = num(o, b->product, 0); o = dcol(l, o, 12); o = num(o, b->type, 0); o = dcol(l, o, 18); hex(o, b->addr); o = put(o + 9, "  "); o = num(o, b->size >> 10, 0); put(o, " KB"); dtext(l); } if (!known.boards) dtext("none");
    dhead(); dtext("DRIVES"); for (i = 0; i < known.drives; i++) { struct drive *d = &known.drive[i]; struct where *w = &where[i]; o = put(l, d->name); o = put(o, "  "); o = put(o, d->dev); o = put(o, " "); o = num(o, d->unit, 0); o = put(o, d->answers ? "  answers  " : "  no answer  "); o = num(o, d->mb, 0); put(o, " MB"); dtext(l);
        o = put(l, "   read "); o = num(o, d->read, 0); o = put(o, "  write "); o = num(o, d->write, 0); put(o, d->fast ? " KB/s, fast memory" : " KB/s, chip memory"); dtext(l); o = put(l, "   from block "); o = num(o, w->start, 0); o = put(o, ", "); o = num(o, w->blocks, 0); o = put(o, " of "); o = num(o, 1 << w->shift, 0); o = put(o, "  Mask "); hex(o, w->mask); put(o + 9, w->near ? "  asks for 24 bit or chip" : ""); dtext(l); } if (!known.drives) dtext("none");
}
static void dshow(int p) {
    char l[80], *o; const char *s = dbg + dpage[p]; int i, n; header("DEBUG"); panel(8, 34, 624, 202, 0); for (i = 0; i < dlast[p]; i++) { for (o = l, n = 0; *s != '\n'; s++) if (n++ < 74) *o++ = *s; *o = 0; s++; txt(24, 40 + i * 9, l, i ? INK : GOLD); }
    o = num(l, p + 1, 0); o = put(o, " OF "); o = num(o, dpages, 0); put(o, "   LEFT, RIGHT: PAGES   MENU: ESC"); txt(24, 243, l, INK); right(616, 243, "SAVE RESULTS KEEPS IT ALL", SOFT); pagelist(1);
}
static void debug(void) {
    int p = 0, e; dend = dbg; *dend = 0; dpages = dlines = 0; hush(); arm = 0; { extern u32 emu68(void); if (cpukind == 4) arm = emu68(); } if (arm < 1000000) arm = 0;
    paged = 0; count = 0; section("DEBUG"); screen(0, 0, 0, 0, 0); khit = 0; ddhry(); if (!dstop()) dclock(); if (!dstop()) dmem(); if (!dstop()) dsteady(); if (!dstop()) romtest(); if (dstop()) dtext(ikeys & I_BACK ? "(stopped: ESC is down)" : khit & I_BACK ? "(stopped: ESC was pressed)" : "(stopped: right mouse button)"); dmachine(); sputs("#DONE\r\n");
    released(); dshow(0); released(); for (;;) { u32 f = frames; while (frames == f) ; e = input(); if (e & I_BACK) break; if (e & (I_GO | I_LEFT | I_RIGHT)) { p = (p + (e & I_LEFT ? dpages - 1 : 1)) % dpages; dshow(p); } } released();
}
/* Karl's own picture, before the menu. It stands still for five seconds, then it falls to pieces: every dot of it (on slow Amigas every little square) belongs to one
   of up to 256 crowds, and each crowd turns, tumbles, grows and wanders in its own way, always by whole turns: so everything ends up exactly where it was */
#include "b/title.h"
struct bit_ { u16 x; u8 y, k; }; struct crowd { s16 a, b, c, d, x, y; };
#define ONE 4096
#define QUICK __attribute__((optimize("O2")))
QUICK static s32 soft(s32 u) { if (u <= 0) return 0; if (u >= ONE) return ONE; { s16 v = u, q = (s32)v * v >> 12; return 3 * (s32)q - ((s32)q * v >> 11); } }        /* 0 to 1, slowly off and slowly in */
static inline __attribute__((always_inline)) s32 muls(s16 a, s16 b) { s32 r; __asm__("muls.w %2,%0" : "=d"(r) : "0"((s32)a), "d"(b) : "cc"); return r; }        /* the compiler would call a routine for it */
#define q12(a, b) (muls(a, b) + 2048 >> 12)
static s32 wave(int a) { return SN(a) + 4 >> 3; }
QUICK static void crowds(struct crowd *w, int n, s32 t) {         /* t: 0 to ONE */
    static const u8 mix[4] = { 97, 57, 151, 211 }; int k; for (k = 0; k < n; k++, w++) {
        int r = k * mix[0] & 255, q = k * mix[1] + 31 & 255, p = k * mix[2] + 77 & 255, v = k * mix[3] + 5 & 255; s32 u = t + (t >> 2) - r * 4, f, e, sx, sy, co, si, big_; if (u < 0) u = 0; if (u > ONE) u = ONE;       /* some leave later than others */
        f = soft(u); e = q12(soft(u * 5), ONE - soft((u - ONE * 6 / 10) * 5 / 2)); { int a = (f * ((q & 1 ? 1 : -1) * (1 + (q >> 1) % 3))) >> 2; co = wave(a + 256); si = wave(a); }
        big_ = ONE + q12(e, p * 28 - 2600 + (wave(u + p * 4) >> 2)); sx = q12(big_, wave((f * (v % 3) >> 2) + 256)); sy = q12(big_, wave((f * (v / 3 % 3) >> 2) + 256));        /* tumbling: a side seen narrow is a turn into the depth */
        w->a = q12(co, sx); w->b = -q12(si, sy); w->c = q12(si, sx); w->d = q12(co, sy); w->x = q12(e, wave(u / 3 + r * 4) * 120 >> 12); w->y = q12(e, wave(u / 2 + q * 4) * 90 >> 12); }
}
/* the squares: their bits lie ready in rows, and a table moves them to their place in the word: no shifting */
static u32 (*const moved)[16] = (u32 (*)[16])(texture + 4096); static u8 *const rows = big + 28000;
QUICK static void pieces(const struct bit_ *q, int n, int size, const struct crowd *w, u8 *to) {
    u16 maxx = 320 - size, maxy = 256 - size; const u8 *s = rows; for (; n; n--, q++, s += size * 3) {
        const struct crowd *g = w + q->k; s16 hx = (q->x & 511) - 160, hy = q->y - 128, x = (muls(g->a, hx) + muls(g->b, hy) + 2048 >> 12) + g->x + 160, y = (muls(g->c, hx) + muls(g->d, hy) + 2048 >> 12) + g->y + 128, c = q->x >> 12; u8 *d;
        if ((u16)x > maxx || (u16)y > maxy) continue; d = to + (u16)y * (u16)40;
        if (size == 1) { int m = 128 >> (x & 7); d += x >> 3; if (c & 1) *d |= m; if (c & 2) d[10240] |= m; if (c & 4) d[20480] |= m; continue; }
        { const u32 *m = moved[x & 15]; const u8 *v = s; d += x >> 4 << 1; for (; c; c >>= 1, v += size, d += 10240) if (c & 1) { if (size == 8) { const u32 *b = (const u32 *)(work + 122880) + (x & 15) * 256; u32 *e = (u32 *)d; const u8 *z = v; u16 j = 7, k; do { k = *z++; k += k; k += k; if (k) *e |= *(const u32 *)((const u8 *)b + (s16)k); e += 10; } while (j--); continue; } *(u32 *)d |= m[v[0]]; *(u32 *)(d + 40) |= m[v[1]]; if (size == 4) { *(u32 *)(d + 80) |= m[v[2]]; *(u32 *)(d + 120) |= m[v[3]]; } } }
    }
}
static int cut(struct bit_ *q, int size, int kinds, const u8 *s) {
    int x, y, i, r, n = 0, mask = (1 << size) - 1; u8 *v = rows; for (x = 0; x < 16; x++) for (i = 0; i < 16; i++) moved[x][i] = (u32)i << (32 - size) >> x; if (size == 8) for (x = 0; x < 16; x++) for (i = 0; i < 256; i++) ((u32 *)(work + 122880))[x << 8 | i] = (u32)i << 24 >> x;        /* whole bytes: 16 KB behind the pictures */
    for (y = 0; y < 256; y += size) for (x = 0; x < 320; x += size) { int c = 0; const u8 *f = s + y * 40 + (x >> 3); if (!(x & 7) && size == 1 && !(f[0] | f[10240] | f[20480])) { x += 7; continue; }
        for (i = 0; i < 3; i++) for (r = 0; r < size; r++) { int b = f[i * 10240 + r * 40] >> (8 - size - (x & 7)) & mask; if (b) c |= 1 << i; if (size > 1) v[i * size + r] = b; }
        if (!c) continue; if ((u8 *)(q + n + 1) > (size > 1 ? rows : big + sizeof big) || size > 1 && v + size * 6 > big + sizeof big) return n; q[n].x = x | c << 12; q[n].y = y; q[n++].k = (rand32() >> 4) % kinds; if (size > 1) v += size * 3; }
    return n;
}
static int tpressed(void) { return input() & (I_GO | I_BACK); }
static void titlepicture(void) {
    u8 *s = work, *to; int i, n, size = is020 ? 1 : 8, kinds, slot = 1, f = 0, stop = 0; u32 at, t; struct bit_ *q = (struct bit_ *)big; struct crowd *w = (struct crowd *)texture;
    for (i = 0; i < 30720 * 4 / 4; i++) ((u32 *)work)[i] = 0; cpu->unpack(TITLE, s);
    { const char *c = VERSION; u8 *d = s + 100 * 40 + 19; int p, k = 0; while (TITLEPAL[k] != 0xdd8800) k++; for (; *c; c++, d++) for (i = 0; i < 8; i++) for (p = 0; p < 3; p++) if (k >> p & 1) d[p * 10240 + i * 40] |= FONT[(u8)*c - 32][i]; }        /* the number of the build, in Karl's orange, beside his words: it flies along */
    depth = 3; showplanes(s, 10240); bare(3, 0x3200, 0); for (i = 0; i < 8; i++) colour(i, TITLEPAL[i]); sputs("#TITLE\r\n"); released(); at = frames;
    for (;; size *= 2) { kinds = is020 ? size == 4 ? 64 : 256 : 24; n = cut(q, size, kinds, s); t = now(); crowds(w, kinds, 1200); pieces(q, n, size, w, work + 30720); t = now() - t; if (size >= 4 || t < E / 22) break; }        /* as fine as this processor can move them */
    while (frames - at < (u32)hz * 5 && !stop) { t = frames; while (frames == t) ; stop = tpressed(); }
    for (at = frames; !stop; ) { u32 g = (frames - at) * (ONE / 8) / (hz * 9 / 8); if (g >= ONE) break; to = work + 30720 * slot; bclear(to, 20, 768); crowds(w, kinds, g); bw(); pieces(q, n, size, w, to); sync(); showplanes(to, 10240); present(); sync(); slot = slot == 3 ? 1 : slot + 1; f++; stop = tpressed(); }
    { char l[60], *o = put(l, "#TITLE "); o = num(o, n, 0); o = put(o, " of "); o = num(o, size, 0); o = put(o, ", pictures "); num(o, f, 0); sputs(l); sputs("\r\n"); }
    sync(); showplanes(s, 10240); present(); sync(); for (at = frames; frames - at < (u32)hz * 2 && !stop; ) { t = frames; while (frames == t) ; stop = tpressed(); } released();
}
