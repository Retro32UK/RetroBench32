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
static u16 calm(void) { u16 sr; __asm__ volatile("move.w %%sr,%0\n\tor.w #0x700,%%sr" : "=d"(sr) : : "cc", "memory"); return sr; }
static void uncalm(u16 sr) { __asm__ volatile("move.w %0,%%sr" : : "d"(sr) : "cc", "memory"); }
/* three seconds of Dhrystones 2.1, so many rounds between two looks at the clock; quiet: nothing interrupts them */
static u32 rounds(u32 some, int quiet) {
    char l[100], *o; u32 t, a = 0, n = 0, looks = 0, r, in = 0; u16 sr;
    o = num(l, some, 0); put(o, " ROUNDS AT A TIME"); doing(l); dhry21_init(); dhry21(some > 5000 ? 5000 : some);       /* an emulator that translates has seen it by now */
    if (arm) a = armnow(); t = now();
    if (quiet) { u32 u; do { sr = calm(); u = now(); dhry21(some); in += now() - u; uncalm(sr); n += some; looks++; } while (now() - t < SECS(3)); t = in; }     /* only what lies inside counts, as in xSysInfo */
    else { do { dhry21(some); n += some; looks++; } while (now() - t < SECS(3)); t = now() - t; }
    if (arm) a = armnow() - a; r = per(n, t, 1);
    o = num(l, some, 0); o = put(o, quiet ? " a time, no interrupts" : " a time"); o = dcol(l, o, 34); o = num(o, r, 0); o = put(o, " a second"); o = dcol(l, o, 54); o = num(o, looks, 0); o = put(o, " batches"); dtext(l);
    if (arm && !quiet) { o = put(l, "   by the clock of the ARM"); o = dcol(l, o, 34); o = num(o, perarm(n, a), 0); put(o, " a second"); dtext(l); }
    return r;
}
static void ddhry(void) {
    static const u32 some[5] = { 10, 50, 500, 5000, 50000 }; u32 r = 0, few = 0; int i; char l[60]; dhead(); dtext("DHRYSTONES 2.1: THREE SECONDS, IN BATCHES"); dtext("RetroBench32 looks at the clock after every batch:"); dtext(is020 ? "50 rounds on this processor. xSysInfo: about 75 ms." : "10 rounds on this processor. xSysInfo: about 75 ms."); dtext("");
    for (i = is020; i < 5 && !dstop(); i++) {
        if (r && some[i] / r >= 10) { put(num(l, some[i], 0), " a time: left out, too slow for it"); dtext(l); continue; }
        r = rounds(some[i], 0); if (!few) few = r; }
    if (dstop() || !r) return; { u32 n = r * 3 / 40; if (r > 0x50000000) n = r / 14; if (!n) n = 1; dtext(""); dtext("The way of xSysInfo, batches of about 75 ms:"); r = rounds(n, 0); if (dstop()) return; r = rounds(n, 1); }
    dtext(""); { u32 a = few, b = r; while (b > 4000000) a >>= 1, b >>= 1; if (b) dval("The disk's own way shows", a * 1000 / b, 1, "% of the last figure"); }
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
/* the memory figures the way the tests take them, and with a look at the clock only every 50 ms */
static void bhot(u32 n) { while (n > 256) hotread(bt->fast, 32768), n -= 256; hotread(bt->fast, 128 * n); }
static u8 *readat; static void bread(u32 n) { while (n--) { chipread(readat, 16384); chipread(readat, 16384); } }
static void bfill(u32 n) { while (n--) fill(bt->fast, 65536); }
static void dtwo(const char *n, u32 a, void (*f)(u32), u32 kb) { char l[100], *o; u32 t, m; if (dstop()) return; m = batch(f, &t); m = per(m, t, kb); o = dcol(l, put(l, n), 22); o = num(o, a, 0); o = dcol(l, o, 38); o = num(o, m, 0); o = dcol(l, o, 54); while (m > 4000000) a >>= 1, m >>= 1; if (m) { o = num(o, a * 1000 / m, 1); put(o, " %"); } dtext(l); }
static void dmem(void) {
    u32 t, n; dhead(); dtext("MEMORY, KB/s: AS THE DISK DOES IT, AND WITH FEW LOOKS AT THE CLOCK"); dtext("                      disk            few looks       disk shows"); doing("MEMORY");
    readat = work; t = now(); n = 0; do { chipread(work, 4096); n += 16; } while (now() - t < SECS(1)); dtwo("Chip read", per(n, now() - t, 1), bread, 128);
    if (bt->fast && bt->fastsize >= 65536) { readat = bt->fast; dtwo("Fast read", fastread(bt->fast, 16384, 1, 1), bread, 128); if (dstop()) return; t = now(); n = 0; do { fill(bt->fast, 65536); n += 64; } while (now() - t < SECS(1)); dtwo("Fast write", per(n, now() - t, 1), bfill, 64); if (is020 && !dstop()) dtwo("Data cache read", cacheread(1, 1), bhot, 64); }
    readat = (u8 *)0xf80000; if (!dstop()) dtwo("Kickstart ROM read", fastread(readat, 16384, 1, 1), bread, 128);
}
/* the same thing eight times: a steady machine gives the same figure */
static void dsteady(void) {
    static const char *const nm[3] = { "Clock", "Dhrystones (SysInfo)", "Chip read" }, *const un[3] = { "MHz", "a second", "KB/s" }; static const u16 cyc[6] = { 818, 818, 208, 208, 103, 101 }; int k, i; char l[100], *o; dtext(""); dtext("THE SAME EIGHT TIMES: LOWEST, HIGHEST"); doing("IS IT STEADY?");
    for (k = 0; k < 3; k++) { u32 lo = ~0u, hi = 0; for (i = 0; i < 8 && !dstop(); i++) { u32 t = now(), n = 0, v, some = is020 ? 400 : 100; do { if (k == 0) adds(some), n += some; else if (k == 1) dhry(is020 ? 100 : 10), n += is020 ? 100 : 10; else chipread(work, 4096), n += 16; } while (now() - t < E / 2); t = now() - t; v = k ? per(n, t, 1) : per(n, t, cyc[cpukind]) / 10000; if (v < lo) lo = v; if (v > hi) hi = v; }
        if (!hi) return; o = dcol(l, put(l, nm[k]), 22); o = num(o, lo, k ? 0 : 2); o = dcol(l, o, 38); o = num(o, hi, k ? 0 : 2); o = put(o, " "); put(o, un[k]); dtext(l); }
}
static void dmachine(void) {
    int i; u32 v; char l[100], *o; dhead(); dtext("WHAT THE PROGRAM KNOWS ABOUT THE MACHINE"); 
    o = put(dcol(l, put(l, "Machine"), 34), ""); machine(o); dtext(l); o = put(dcol(l, put(l, "Runs on"), 34), known.on ? onname() : "nothing gave an emulator away"); dtext(l); if (known.host[0]) { o = put(dcol(l, put(l, "Host"), 34), known.host); dtext(l); }
    dhex("AttnFlags", bt->attn); dhex("VPOSR", W16(4)); dhex("LISAID", W16(0x7c)); if (is020) dhex("CACR", cacr(0, 0)); if (cpukind == 5) dhex("PCR", pcr());
    if (cpukind) { __asm__ volatile(".word 0x4e7a,0x0801\n\tmove.l %%d0,%0" : "=d"(v) : : "d0", "cc"); dhex("VBR", v); }
    dhex("Program at", (u32)_image); dhex("Chip memory for the tests at", (u32)chip); dhex("Fast memory for the tests at", (u32)bt->fast); dval("  of that", bt->fastsize >> 10, 0, "KB");
    dval("Free chip memory at the start", bt->freechip >> 10, 0, "KB"); dval("Free other memory at the start", bt->freefast >> 10, 0, "KB"); { char *q = dcol(l, put(l, "exec.library"), 34); q = num(q, known.execver, 0); q = put(q, "."); num(q, known.execrev, 0); dtext(l); }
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
    paged = 0; count = 0; section("DEBUG"); screen(0, 0, 0, 0, 0); khit = 0; ddhry(); if (!dstop()) dclock(); if (!dstop()) dmem(); if (!dstop()) dsteady(); if (dstop()) dtext("(stopped)"); dmachine(); sputs("#DONE\r\n");
    released(); dshow(0); released(); for (;;) { u32 f = frames; while (frames == f) ; e = input(); if (e & I_BACK) break; if (e & (I_GO | I_LEFT | I_RIGHT)) { p = (p + (e & I_LEFT ? dpages - 1 : 1)) % dpages; dshow(p); } } released();
}
/* Karl's own picture, before the menu: until somebody presses something, or for eight seconds */
#include "b/title.h"
static void titlepicture(void) {
    int i; u32 f; for (i = 0; i < 30720 / 4; i++) ((u32 *)work)[i] = 0; cpu->unpack(TITLE, work); depth = 3; showplanes(work, 10240); bare(3, 0x3200, 0); for (i = 0; i < 8; i++) colour(i, TITLEPAL[i]); sputs("#TITLE\r\n");
    released(); f = frames; while (frames - f < (u32)hz * 8 && !(input() & (I_GO | I_BACK))) { u32 g = frames; while (frames == g) ; } released();
}
