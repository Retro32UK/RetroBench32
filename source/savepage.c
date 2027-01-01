/* SPDX-License-Identifier: GPL-3.0-or-later
   Saves the results: what it says and asks, and what is in the file. Included by menu.c; save.c does it. */
#include "save.h"
#ifdef DEBUGDISK
extern char dbg[], *dend;
#define SOMETHING (dhrys || sect || dend != dbg)
#else
#define SOMETHING (dhrys || sect)     /* any test will do */
#endif
/* Keep one copy of the padding loop on machines with 1 MB. */
static char *__attribute__((noinline)) col(char *o, const char *from, int n) { while (o - from < n) *o++ = ' '; *o = 0; return o; }
static char *itemcol(char *o, const char *name) { return col(put(o, name), o, 26); }
static char *savevalue(char *o, const char *name, u32 v, int dec, const char *suffix) {
    return put(num(itemcol(o, name), v, dec), suffix);
}
/* Same name, device and unit in the original drive summary and the full partition table. */
static char *savedrives(char *o, int details) {
    int i; char *line;
    for (i = 0; i < known.drives; i++) {
        const struct drive *d = &known.drive[i];
        if (!details && !d->read) continue;
        line = o;
        o = put(o, d->name); *o++ = ' '; o = put(o, d->dev); *o++ = ' ';
        o = col(num(o, d->unit, 0), line, 34);
        if (!details) {
            o = num(put(o, "read "), d->read, 0);
            if (d->write) o = num(put(o, ", write "), d->write, 0);
            o = put(o, d->fast ? " KB/s, into fast memory\n" : " KB/s, into chip memory\n");
            continue;
        }
        o = d->mb ? partsize(o, d->mb) : put(o, "-");
        o = put(col(o, line, 45), !d->read ? "-" : d->fast ? "fast" : "chip");
        o = col(o, line, 52); o = d->read ? num(o, d->read, 0) : put(o, "no answer");
        o = col(o, line, 64);
        if (d->write) o = num(o, d->write, 0);
        else o = put(o, !d->answers ? "-" : !d->parted ? "no partition" : d->wrote == W_DONE ? "no rate" : writestate[d->wrote]);
        *o++ = '\n';
    }
    return o;
}
static char *saveheading(char *o, const char *heading, int count) {
    o = put(o, heading); return count ? o : put(o, "None reported\n");
}
/* Use the readings already taken. Each hex() writes a dollar sign and eight digits. */
static char *savedetails(char *o) {
    char *line; int i; u32 v;
    o = put(o, "\nHardware (WhichAmiga)\n");
    for (i = 0; i < nhw; i++) {
        o = itemcol(o, i == 1 ? "CPU at detection" : HW[i].name[0] ? HW[i].name : "Host");
        o = put(o, HW[i].is); *o++ = '\n';
    }
    if ((v = figure("Clock"))) o = savevalue(o, "CPU test clock", v, 2, " MHz\n");
    if (unsteady) o = put(o, "Clock not steady\n");
    { extern u32 strays; if (strays) { o = straytext(o); o = put(o, "\n(put right, but not a good sign: check the Kickstart ROM and its socket)\n"); } }
    o = savevalue(o, "Free chip memory", bt->freechip >> 10, 0, " KB\n");
    o = savevalue(o, "Free other memory", bt->freefast >> 10, 0, " KB\n");
    o = itemcol(o, "Program address"); hex(o, (u32)_image); o += 9; *o++ = '\n';
    o = put(itemcol(o, "Data cache"), cachetext()); *o++ = '\n';

    o = saveheading(o, "\nAutoConfig cards\n", known.boards);
    for (i = 0; i < known.boards; i++) {
        const struct board *b = &known.board[i]; line = o;
        __asm__("" : "+a"(b));       /* else the compiler takes the odd address of the type for its base, and build.py cannot tell that from a fault of the 68000 */
        o = put(o, (b->type & 0xc0) == 0x80 ? "Z3  " : "Z2  "); hex(o, b->addr); o += 9;
        o = amount(put(o, "  "), b->size >> 10); o = boardid(col(o, line, 26), b);
        o = boardname(put(o, "  "), b, 41); *o++ = '\n';
    }
    o = saveheading(o, "\nMemory map\n", known.mems);
    for (i = 0; i < known.mems; i++) {
        const struct mem *m = &known.mem[i]; u32 a = m->lower & 0xffff8000, z = (m->upper + 0x7fff) & 0xffff8000;
        line = o; hex(o, a); o = put(o + 9, " - "); hex(o, z - 1);
        o = amount(col(o + 9, line, 26), (z - a) >> 10);
        o = put(col(o, line, 39), memkind(m, a)); *o++ = '\n';
    }

    o = saveheading(o, "\nPartition details\n", known.drives);
    if (known.drives) o = put(o, "Name, device and unit             Size       Into   Read KB/s   Write KB/s\n");
    o = savedrives(o, 1);

    if (xdhrys || chipspeed || mark3d || dhrys) o = put(o, "\nComparisons\n");
    if (xdhrys) o = savevalue(o, "xSysInfo MIPS", ratio100(xdhrys, 1757), 2, "\n");
    if (chipspeed) o = savevalue(o, "Chip read vs A600", chipspeed, 2, " x\n");
    if (mark3d) {
        o = savevalue(o, "3D vs stock A1200", mark3d, 2, " x\n");
        o = savevalue(o, "3D vs A500 with 1 MB", mark3d * 100 / A500MARK, 2, " x\n");
    }
    if (dhrys) for (i = 0; i < (int)(sizeof REF / sizeof *REF); i++) {
        line = o; o = put(put(o, "Dhrystones vs "), REF[i].name); *o++ = ' '; o = put(o, REF[i].mhz);
        o = col(put(o, " MHz"), line, 39); o = num(o, ratio100(dhrys, REF[i].dhry), 2); o = put(o, " x\n");
    }
    return o;
}
static void savetext(void) {
    char *o = (char *)chip + 0x3c000; int i, sect_ = -1; u32 s = overall(), ms = memscore();
    saving.text = o; o = put(o, "RetroBench32 " VERSION KIND ", retro32.com\n\n"); o = machine(o); *o++ = '\n';
    if (known.on) { o = put(o, known.on == ON_UAE ? "In an emulator: WinUAE, FS-UAE or Amiberry" : known.on == ON_COPPERLINE ? "In an emulator: Copperline" : known.on == ON_BIGMIG ? "On BigMig: FPGA chips, an emulated processor" : known.on == ON_PI4000 ? "In an emulator: Pi4000" : known.on == ON_OTHER ? "In an emulator or FPGA, it seems" : known.on == ON_PIALL ? "In an emulator: a PiStorm that emulates the chips as well" : "With a PiStorm"); *o++ = '\n'; }
    if (s) { *o++ = '\n'; o = savevalue(o, "OVERALL SCORE", s, 0, "\n"); }
    if (ms) { if (!s) *o++ = '\n'; o = savevalue(o, "MEMORY SCORE", ms, 0, "   (100: a 68030 at 50 MHz)\n"); }
    for (i = 0; i < nr; i++) {
        if (R[i].sect / 10 != sect_) { sect_ = R[i].sect / 10; *o++ = '\n'; }
        o = savevalue(o, R[i].name, R[i].value, R[i].dec, " "); o = put(o, R[i].unit); *o++ = '\n';
    }
    if (dhrys) o = put(o, "\nThe score goes by the Dhrystones of SysInfo. Dhrystones 2.1 are there to compare with xSysInfo.\n");
    if (known.drives) o = savedrives(put(o, "\nHard drives\n"), 0);
    /* Last 16 KB of chip. Allow 6 KB for the details (18 hardware lines, at most 9 cards, 7 banks and 12 drives)
       and leave the ranking address room even on a machine with every result. */
    if (o - saving.text <= 0x4000 - 6144 - QRROOM - 64) o = savedetails(o);
#ifndef DEBUGDISK
    qrfill(); o = put(o, "\nFor the world ranking, open this address:\n"); o = put(o, qrtext); o = put(o, "\n");
#else
    o = put(o, "\nA test build: its results are not for the world ranking.\n"); if (dend != dbg) { const char *q = dbg; o = put(o, "\n===== DEBUG =====\n"); while (*q && o < saving.text + 0x4000 - 8) *o++ = *q++; *o = 0; }
#endif
    saving.length = o - saving.text;
}
static u8 scr[2]; static u16 sleft[2], sfull[2];     /* the timers the system had in CIA A: we use them ourselves */
void ciaget(void) {         /* for each timer what is left, and what it starts again from: only a forced load shows that */
    int i; CIAA(13) = 0x7f; CIAB(13) = 0x7f; for (i = 0; i < 2; i++) { u8 c = CIAA(14 + i), h = c & (i ? ~1 : ~0x41); scr[i] = c; CIAA(14 + i) = h;
        sleft[i] = CIAA(5 + i * 2) << 8 | CIAA(4 + i * 2); CIAA(14 + i) = h | 0x10; sfull[i] = CIAA(5 + i * 2) << 8 | CIAA(4 + i * 2); }
}
void ciaput(void) {
    int i; for (i = 0; i < 2; i++) { u8 h = scr[i] & ~0x59; CIAA(14 + i) = h; CIAA(4 + i * 2) = sleft[i]; CIAA(5 + i * 2) = sleft[i] >> 8; CIAA(14 + i) = scr[i] & (i ? ~0x10 : ~0x50);
        if ((scr[i] & 9) == 1) { CIAA(4 + i * 2) = sfull[i]; CIAA(5 + i * 2) = sfull[i] >> 8; } }       /* it runs round and round: the next round has its full length again */
}
static void saveresults(void) {
    static const char *const say_[6] = { "SAVED", "THERE IS NO DISK IN THE DRIVE", "THE DISK IS WRITE PROTECTED", "THIS DISK CANNOT BE USED", "THERE IS NOT ENOUGH FREE SPACE", "IT COULD NOT BE SAVED" }; char l[60]; int e, was, hosted = saving.all != 0;
    for (;;) {
        header("SAVE RESULTS"); panel(8, 40, 624, 176, SOMETHING ? "AS A TEXT FILE" : "NOTHING TO SAVE YET");
        if (!(SOMETHING)) { txt(24, 76, "Run the tests first, then come back here.", INK); txt(24, 243, "ESC, RIGHT BUTTON: MENU", INK); pagelist(1); released(); while (!(input() & (I_BACK | I_GO))) { u32 f = frames; while (frames == f) ; } break; }
        if (hosted && everoc) {     /* what the system has in memory went through that as well */
            txt(24, 76, "Not after the processor's speed was changed: to be on the safe side,", INK); txt(24, 88, "nothing is written to a hard drive any more until the next restart.", INK); txt(24, 108, "The code under RESULTS has everything in it: take a photo of that.", SOFT);
            txt(24, 243, "ESC, RIGHT BUTTON: MENU", INK); pagelist(1); released(); while (!(input() & (I_BACK | I_GO))) { u32 f = frames; while (frames == f) ; } break; }
        if (hosted) { txt(24, 68, "The file goes into the drawer that RetroBench32 was started from.", INK); txt(24, 82, "AmigaDOS makes it, as it does for any other program.", SOFT); }
        else { txt(24, 68, "Put a FORMATTED disk with some free space into the drive that you", INK); txt(24, 80, "started from. Not the RetroBench32 disk: that one is full.", INK); }
        txt(24, 104, "Only a new file is added. No file that is there is replaced or changed.", SOFT); txt(24, 116, "Without enough free space nothing is written at all.", SOFT);
        txt(24, 243, "CLICK, FIRE, RETURN: SAVE", INK); right(616, 243, "RIGHT BUTTON, ESC: MENU", INK); pagelist(1); released();
        for (;;) { u32 f = frames; while (frames == f) ; e = input(); if (e & (I_GO | I_BACK)) break; } if (e & I_BACK) break;
        savetext(); txt(24, 146, "SAVING. PLEASE WAIT, and do not take the disk out.", GOLD); box(16, 243, 608, 8, 0);
        saving.buffer = chip + 0x34000; hush(); bw(); sync(); was = STEPS && overclocked ? tfnow() : 0; if (was) tfset(0); LOWTRAP(0); borrow(); LOWTRAP(1); if (was) tfset(was); sputs("#W "); put(put(put(l, say_[saving.result]), saving.result ? "" : ": "), saving.result ? "" : saving.name); sputs(l); sputs("\r\n");
        box(16, 146, 600, 8, PANEL); big2(32, 150, say_[saving.result], saving.result ? HOT : GOLD, 2);
        if (!saving.result) { put(put(l, "The file is called "), saving.name); txt(32, 174, l, INK); if (!hosted) txt(32, 186, "You can take the disk out now.", SOFT); }
        else if (saving.result == S_FORMAT) txt(32, 174, "It has to be an 880 KB disk formatted by Workbench, without DirCache.", INK); else if (saving.result == S_FAILED) txt(32, 174, "What is on the disk has not been changed, as far as can be told.", INK); else txt(32, 174, "Nothing was written.", INK);
        txt(24, 243, "CLICK, FIRE, RETURN: AGAIN", INK); right(616, 243, "RIGHT BUTTON, ESC: MENU", INK); released();
        for (;;) { u32 f = frames; while (frames == f) ; e = input(); if (e & (I_GO | I_BACK)) break; } if (e & I_BACK) break;
    }
    released();
}
