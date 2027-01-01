/* SPDX-License-Identifier: GPL-3.0-or-later
   What this Amiga is made of, in the words of WhichAmiga 1.3.3, and the pages with cards, memory and drives. Included by page.c.
   How the chips are told apart follows xSysInfo (Stefan Reinauer, BSD-2-Clause), the names of cards come from identify.library (Richard Koerber, LGPL 3). */
#include "b/boards.h"
#define B8(a) (*(volatile u8 *)(a))
static struct { const char *name; char is[50]; } HW[18]; static int nhw;
static char *hw(const char *name) { HW[nhw].name = name; return HW[nhw++].is; }
static const char *kickname(int v, int r) {
    switch (v) { case 31: return "1.1"; case 33: return "1.2"; case 34: return "1.3"; case 36: return "2.0"; case 37: return r >= 299 ? "2.05" : "2.04"; case 38: return "2.1"; case 39: return "3.0"; case 40: return "3.1"; case 44: return "3.5"; case 45: return "3.9"; case 46: return "3.1.4"; case 47: return r >= 115 ? "3.2.3" : r >= 111 ? "3.2.2" : r >= 102 ? "3.2.1" : "3.2"; case 48: return "3.3"; } return 0;
}
static void romversion(int *v, int *r) { const u16 *k = (const u16 *)0xf80000; if ((k[0] & 0xfff0) != 0x1110 || k[6] < 30 || k[6] > 99) k = (const u16 *)0xfc0000; *v = k[6]; *r = k[7]; if ((k[0] & 0xfff0) != 0x1110 || *v < 30 || *v > 99) *v = known.execver, *r = known.execrev; }
static char *kick(char *o) { int v, r; const char *n; romversion(&v, &r); n = kickname(v, r); if (n) { o = put(o, n); o = put(o, "  ("); } o = num(o, v, 0); *o++ = '.'; o = num(o, r, 0); return put(o, n ? ")" : ""); }
static char *amount(char *o, u32 kb) { if (kb >= 10240 && !(kb & 1023)) { o = num(o, kb >> 10, 0); return put(o, " MB"); } o = num(o, kb, 0); return put(o, " KB"); }
static int gayle(void) { int i, j, v, first = 0; for (j = 0; j < 4; j++) { v = 0; B8(0xde1000) = 0; for (i = 0; i < 8; i++) v = v << 1 | B8(0xde1000) >> 7; if (!j) first = v; else if (v != first) return 0; } return first == 0xd0 || first == 0xd1 ? first : 0; }
static int fatgary(void) { u8 was = B8(0xde0002), a, b; B8(0xde0002) = 0x80; (void)W16(0x0a); a = B8(0xde0002); B8(0xde0002) = 0; (void)W16(0x0a); b = B8(0xde0002); if (!(a & 0x80) || b & 0x80) return 0; B8(0xde0002) = was; return 1; }
static u32 memsize(int chipmem) { u32 kb = 0; int i; for (i = 0; i < known.mems; i++) if (!(known.mem[i].attr & 2) == !chipmem) kb += (((known.mem[i].upper + 0x7fff) & 0xffff8000) - (known.mem[i].lower & 0xffff8000)) >> 10; return kb; }
static const char *onname(void) { return known.on == ON_UAE ? "an emulator: WinUAE, FS-UAE or Amiberry" : known.on == ON_COPPERLINE ? "an emulator: Copperline" : known.on == ON_PISTORM ? "an Amiga with a PiStorm" : known.on == ON_PIALL ? "a PiStorm that emulates the chips as well" : known.on == ON_BIGMIG ? "BigMig: FPGA chips, an emulated processor" : known.on == ON_PI4000 ? "an emulator: Pi4000" : known.on == ON_OTHER ? "an emulator or FPGA, it seems" : "no emulator found"; }
static void report(void) {
    char *o; int i, den = W16(0x7c) & 255, ag = W16(4) >> 8 & 0x7f, fat = fatgary(), gay = fat ? 0 : gayle(), ram = fat ? B8(0xde0043) : 0, ecs, v, r, ntsc = ag >> 4 & 1; const char *m; static const char *const c[] = { "MC68000", "MC68010", "MC68020", "MC68030", "MC68040", "MC68060" };
    for (i = 0; i < 32; i++) if ((W16(0x7c) & 255) != den) den = 0; if (den == 255) den = 0; ecs = den == 0xfc;
    m = fat ? (aga ? "Amiga 4000" : "Amiga 3000") : gay == 0xd1 ? "Amiga 1200" : gay == 0xd0 ? "Amiga 600" : aga ? (known.cd32 ? "Amiga CD32" : "an Amiga with AGA chips") : known.cdtv ? "Amiga CDTV" : ecs ? "Amiga 500 Plus, or 2000 with ECS" : "Amiga 500, 1000 or 2000";
    if (!fat && !gay && !aga && !known.on) { int k, n = 0; for (i = 0; i < known.boards; i++) { int id = known.board[i].maker; for (k = 0; k < i && known.board[k].maker != id; k++) ; n += k == i && id != 5080; } if (n >= 3) m = "Amiga 2000, going by its cards"; }      /* no other one without AGA and Gayle has the slots */
    put(hw("Your computer"), m);
    o = put(hw("Central processing unit"), cpukind == 5 && !fpu ? "MC68LC060" : cpukind == 4 && !fpu ? "MC68LC040" : cpukind == 2 && !memsize(0) && aga ? "MC68EC020" : c[cpukind]); *o++ = ' '; o = num(o, (mhz + 5) / 10, 1); o = put(o, " MHz"); if (uncached) put(o, " (its cache does not work here)"); if (cpukind == 5) { o = put(o, " (rev "); o = num(o, pcr() >> 8 & 255, 0); put(o, ")"); }
    put(hw("Floating point unit"), !fpu ? "not available" : cpukind == 5 ? "68060fpu" : cpukind == 4 ? "68040fpu" : bt->attn & 0x20 ? "MC68882" : "MC68881");
    o = hw("Memory management unit"); if (cpukind < 3) put(o, "not available"); else if (cpukind == 3) put(o, "68030mmu, unless it is an EC030"); else { o = put(o, cpukind == 5 ? "68060mmu " : "68040mmu "); put(o, bt->chipok ? "not active" : "running"); }
    o = put(hw("Custom graphics chip"), den == 0xf8 ? "AGA Lisa 4203" : ecs ? "ECS Denise 8373" : "OCS Denise 8362"); o = put(o, " (rev "); o = num(o, den & 7, 0); put(o, ")");
    o = hw("Custom animation chip"); if (ag >= 0x20 && (ag & 15) >= 2) { o = put(o, ntsc ? "AGA NTSC Alice 8374, rev " : "AGA PAL Alice 8374, rev "); put(o, (ag & 15) <= 2 ? "0-2" : "3-4"); } else if (ag >= 0x20) { o = put(o, ntsc ? "ECS NTSC " : "ECS PAL "); put(o, fat ? "Super Agnus 8372b 2M" : (gay == 0xd0 || memsize(1) > 1024) ? "Super Agnus 8375 2M" : "Fatter Agnus 8372a 1M"); } else put(o, ntsc ? "OCS NTSC Agnus 8361/8370 512K" : "OCS PAL Agnus 8367/8371 512K");
    o = put(hw("Other custom chips"), "Paula 8364 (rev "); o = num(o, W16(0x16) & 0xfe, 0); o = put(o, ")"); if (ram && ram != 255) { o = put(o, ", Ramsey (rev "); o = num(o, ram, 0); o = put(o, ")"); } if (gay) { o = put(o, ", Gayle (rev "); o = num(o, gay, 0); put(o, ")"); } else put(o, ", Gary");
    put(hw("Graphics system"), aga ? "Amiga AGA" : ag >= 0x20 && ecs ? "Amiga ECS" : ag >= 0x20 ? "Amiga OCS with an ECS Agnus" : "Amiga OCS");
    put(onat = hw("Running on"), onname()); if (known.host[0]) put(hw(""), known.host);
    put(hw("Hardware clock"), known.clock || (known.execver < 36 && (B8(0xdc003f) & 15) == 4) ? "clock found" : "not found");
    amount(hw("Max. chip memory"), memsize(1)); amount(hw("Max. fast memory"), memsize(0));
    romversion(&v, &r); o = num(hw("ROM chip version"), v, 0); *o++ = '.'; o = num(o, r, 0); if (kickname(v, r)) { o = put(o, " (Kickstart "); o = put(o, kickname(v, r)); put(o, ")"); }
    if (known.execver && known.execver != v) { o = num(hw("ReKicked, exec version"), known.execver, 0); *o++ = '.'; o = num(o, known.execrev, 0); }
    if (gay) put(hw("PCMCIA slot"), B8(0xda8000) & 0x40 ? "a card is in it" : "empty"); num(hw("Floppy drives"), known.floppies, 0);
    for (i = 0; i < nhw; i++) { sputs("#W "); sputs(HW[i].name); sputs(": "); sputs(HW[i].is); sputs("\r\n"); }
    for (i = 0; i < known.boards; i++) { char l[40]; struct board *b = &known.board[i]; o = put(l, "#B "); o = num(o, b->maker, 0); *o++ = '/'; o = num(o, b->product, 0); *o++ = ' '; num(o, b->size >> 10, 0); sputs(l); sputs(" KB\r\n"); }
    for (i = 0; i < known.drives; i++) { char l[100]; struct drive *d = &known.drive[i]; o = put(l, "#H "); o = put(o, d->name); *o++ = ' '; o = put(o, d->dev); *o++ = ' '; o = num(o, d->unit, 0); o = put(o, " MB "); o = num(o, d->mb, 0); o = put(o, " read "); o = num(o, d->read, 0); o = put(o, " write "); o = num(o, d->write, 0); o = put(o, " state "); o = num(o, d->wrote, 0); if (d->read) put(o, d->fast ? " fast" : " chip"); sputs(l); sputs("\r\n"); }
}
static void hardware(void) { int i; panel(8, 34, 624, 202, "THE HARDWARE, AS WHICHAMIGA DESCRIBES IT"); for (i = 0; i < nhw; i++) { right(216, 54 + i * 11, HW[i].name, SOFT); txt(232, 54 + i * 11, HW[i].is, INK); } }
static char *boardname(char *o, const struct board *b, int room) {      /* maker and product, as far as they are known */
    const volatile u8 *p = BOARDS;        /* volatile, or gcc reads a word from an odd address */ char *end = o + room; for (;;) { int id = p[0] << 8 | p[1], n = p[2], hit = id == b->maker; if (!n) break; p += 3; if (hit) while (*p && o < end) *o++ = *p++; while (*p) p++; p++;
        while (n--) { int is = *p++; if (hit && is == b->product) { if (o < end) *o++ = ' '; while (*p && o < end) *o++ = *p++; *o = 0; return o; } while (*p) p++; p++; } if (hit) return put(o, ": unknown card"); }
    return put(o, "not in the list of known cards");
}
/* The memory on its own: reading, writing and copying fast memory, the wait for a single value, and fast to chip, which counts twice because every game and demo
   does it. A harmonic mean, so that one very good figure does not hide a bad one. 100 is a real 68030 at 50 MHz (an accelerator in an Amiga 2000). Not in the overall score */
static u32 memscore(void) {
    static const struct { const char *fast, *slow; u32 is; } M[5] = { { "Fast read", "Slow read", 19327 }, { "Fast write", "Slow write", 26592 }, { "Copy fast-fast", "Copy slow-slow", 11084 }, { "Copy fast-chip", "Copy slow-chip", 2886 }, { "Fast memory, random", "Slow memory, random", 235 } };
    u32 v, sum = 0; int i; for (i = 0; i < 5; i++) { if (!(v = figure(M[i].fast)) && !(v = figure(M[i].slow))) return 0; sum += i == 4 ? v * 1000 / M[i].is * 100 : M[i].is * 100000 / v * (i == 3 ? 2 : 1); } return sum ? 60000000 / sum : 0;
}
/* Shared with the saved report. */
static char *boardid(char *o, const struct board *b) {
    o = num(o, b->maker, 0); *o++ = '/'; return num(o, b->product, 0);
}
static const char *__attribute__((noinline)) memkind(const struct mem *m, u32 a) {
    return m->attr & 2 ? "chip memory" : a >= 0xc00000 && a < 0xe00000 ? "slow memory" : a < 0x1000000 ? "fast memory, 24 bit" : "fast memory, 32 bit";
}
static void cards(void) {
    int i; char l[80], *o; panel(8, 34, 624, 106, "CARDS (ZORRO AND OTHERS WITH AUTOCONFIG)"); panel(8, 144, 624, 92, "MEMORY");
    for (i = 0; i < known.boards; i++) { struct board *b = &known.board[i]; int y = 54 + i * 9; boardid(l, b); txt(24, y, l, SOFT); boardname(l, b, 41); txt(112, y, l, INK); txt(448, y, (b->type & 0xc0) == 0x80 ? "Z3" : "Z2", SOFT); hex(l, b->addr); txt(472, y, l, SOFT); amount(l, b->size >> 10); right(616, y, l, INK); }
    if (!known.boards) { txt(24, 62, "None. Many accelerators and memory cards do not announce themselves this", INK); txt(24, 74, "way: what they bring is listed under MEMORY.", INK); }
    for (i = 0; i < known.mems; i++) { struct mem *m = &known.mem[i]; int y = 164 + i * 9; u32 a = m->lower & 0xffff8000, z = (m->upper + 0x7fff) & 0xffff8000; hex(l, a); txt(24, y, l, SOFT); txt(104, y, "-", SOFT); hex(l, z - 1); txt(120, y, l, SOFT); txt(232, y, memkind(m, a), INK); amount(l, (z - a) >> 10); right(496, y, l, INK); }
    if (memscore()) { o = put(l, "MEMORY SCORE "); num(o, memscore(), 0); right(616, 149, l, GOLD); }
    if (figure("Fast 4 MB read")) { o = put(l, "4 MB OF IT:  read "); o = num(o, figure("Fast 4 MB read"), 0); o = put(o, ", write "); o = num(o, figure("Fast 4 MB write"), 0); o = put(o, " KB/s, random "); o = num(o, figure("Fast 4 MB random"), 0); put(o, " ns"); txt(24, 226, l, GOLD); }
}
static char *partsize(char *o, u32 mb) {
    if (mb >= 10240) return put(num(o, mb * 10 / 1024, 1), " GB");
    return put(num(o, mb, 0), " MB");
}
static const char *const writestate[] = { "not measured", "", "protected", "unsteady", "FAILED", "not possible" };
static void drives(void) {
    int i, y; char l[40]; panel(8, 34, 624, 202, "HARD DRIVES AND THEIR PARTITIONS");
    txt(24, 54, "NAME", SOFT); txt(96, 54, "DEVICE", SOFT); right(280, 54, "UNIT", SOFT); right(352, 54, "SIZE", SOFT); txt(368, 54, "INTO", SOFT); right(488, 54, "READ KB/s", SOFT); right(608, 54, "WRITE KB/s", SOFT);
    for (i = 0; i < known.drives; i++) { struct drive *d = &known.drive[i]; y = 66 + i * 10; txt(24, y, d->name, INK); txt(96, y, d->dev, SOFT); num(l, d->unit, 0); right(280, y, l, SOFT); if (d->mb) { partsize(l, d->mb); right(352, y, l, INK); } if (d->read) txt(368, y, d->fast ? "fast" : "chip", SOFT); num(l, d->read, 0); right(488, y, d->read ? l : "no answer", d->read ? GOLD : SOFT); num(l, d->write, 0); right(608, y, !d->answers ? "" : !d->parted ? "no partition" : d->write ? l : writestate[d->wrote], d->write ? GOLD : SOFT); }
    if (!known.drives) txt(24, 80, "None found.", INK);
    txt(24, 200, "Writing is measured if you hold the right button when asked at the start.", SOFT); txt(24, 212, "It puts back what is there, and checks it: no files, no space needed.", SOFT); txt(24, 224, "INTO: the memory it was read into. Chip holds a fast drive back.", SOFT);
}

static void three(void) {      /* what the 3D tests found, and in what kind of Amiga */
    static const char *const nm[5] = { "The Retro32 scene", "Flat shaded", "Gouraud shaded", "Environment map", "Landscape" }; static const u8 from[5] = { 4, 0, 1, 2, 3 }; int i, y; char l[64], *o; const int V = 136;
    for (i = 0; i < NB; i++) bars[i].v = 0, barpx[i] = 336, bars[i].y = 170, bars[i].c = COOL; panel(8, 34, 304, 104, "RETROBENCH3D SCORE"); panel(328, 34, 304, 104, "PICTURES, RAYS AND PATHS A SECOND");
    if (mark3d) { num(l, mark3d, 0); big2(32, 60, l, INK, 3); o = put(l, "x "); o = num(o, mark3d, 2); put(o, " an A1200 as it was sold"); txt(24, 102, l, INK); o = put(l, "x "); o = num(o, mark3d * 100 / A500MARK, 2); put(o, " an A500 with 1 MB"); txt(24, 113, l, INK); } else txt(24, 66, "Not measured yet", GOLD);
    txt(24, 126, "Drawn by the processor. A1200 = 100", SOFT); for (i = 0; i < 5; i++) { u32 v = fps3d[from[i]]; y = 54 + i * 10; txt(344, y, nm[i], i ? SOFT : INK); if (v) { num(l, v, 2); right(616, y, l, i ? INK : GOLD); } else right(616, y, "-", SOFT); }
    for (i = 0; i < 3; i++) { static const char *const more[3] = { "TerribleFire (not in score)", "Ray tracing (not in score)", "Path tracing (not in score)" }; u32 v = !i ? burnfps : i == 1 ? raysps : pathsps; y = 107 + i * 10; txt(344, y, more[i], SOFT); if (v) num(l, v, i ? 0 : 2); else put(l, "-"); right(616, y, l, INK); }
    panel(8, 146, 624, 90, "MEASURED ON"); y = 165;
#define ROW(t) (txt(24, y, t, SOFT), txt(V, y, l, INK), y += 10)
    put(l, HW[0].is); ROW("System"); o = put(l, HW[1].is); o = put(o, fpu ? ", with FPU" : ", no FPU"); ROW("Processor"); o = put(l, aga ? "AGA" : W16(4) & 0x2000 ? "ECS" : "OCS"); o = put(o, hz == 50 ? ", PAL" : ", NTSC"); o = put(o, "   Kickstart "); kick(o); ROW("Chips, system");
    o = amount(l, memsize(1)); o = put(o, " chip + "); o = amount(o, memsize(0)); o = put(o, " other   Program runs in "); { u32 a = (u32)_image; put(o, a < 0x200000 ? "chip" : a >= 0xc00000 && a < 0xe00000 ? "slow" : "fast"); } ROW("Memory");
    if (!known.boards) { put(l, "none that announce themselves"); ROW("Cards"); }
    for (i = 0; i < known.boards && i < 3; i++) { struct board *b = &known.board[i]; if (i == 2 && known.boards > 3) { o = put(l, "and "); o = num(o, known.boards - 2, 0); put(o, " more, see the page with the cards"); } else { o = boardname(l, b, 41); o = put(o, "  "); amount(o, b->size >> 10); } ROW(i ? "" : "Cards"); }
    { extern u32 strays; if (strays && known.boards < 3) { o = num(l, strays, 0); put(o, " interrupts went astray: check the ROM"); txt(24, y, "Fault", HOT); txt(V, y, l, HOT); } }
}
