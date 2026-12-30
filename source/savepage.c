/* SPDX-License-Identifier: GPL-3.0-or-later
   Saves the results: what it says and asks, and what is in the file. Included by menu.c; save.c does it. */
#include "save.h"
#ifdef DEBUGDISK
extern char dbg[], *dend;
#define SOMETHING (dhrys || dend != dbg)
#else
#define SOMETHING dhrys
#endif
static char *col(char *o, const char *from, int n) { while (o - from < n) *o++ = ' '; *o = 0; return o; }
static void savetext(void) {
    char *o = (char *)chip + 0x3c000, *line; int i, sect_ = -1; u32 s = overall(); saving.text = o; o = put(o, "RetroBench32 " VERSION KIND ", retro32.com\n\n"); line = o; o = machine(o); o = put(o, "\n"); if (known.on) { o = put(o, known.on == ON_UAE ? "In an emulator: WinUAE, FS-UAE or Amiberry" : known.on == ON_COPPERLINE ? "In an emulator: Copperline" : known.on == ON_PI4000 ? "In an emulator: Pi4000" : known.on == ON_OTHER ? "In an emulator or FPGA, it seems" : known.on == ON_PIALL ? "In an emulator: a PiStorm that emulates the chips as well" : "With a PiStorm"); o = put(o, "\n"); }
    if (s) { o = put(o, "\n"); line = o; o = put(o, "OVERALL SCORE"); o = col(o, line, 26); o = num(o, s, 0); o = put(o, "\n"); }
    if (memscore()) { if (!s) o = put(o, "\n"); line = o; o = put(o, "MEMORY SCORE"); o = col(o, line, 26); o = num(o, memscore(), 0); o = put(o, "   (100: a 68030 at 50 MHz)\n"); }
    for (i = 0; i < nr; i++) { if (R[i].sect / 10 != sect_) { sect_ = R[i].sect / 10; o = put(o, "\n"); } line = o; o = put(o, R[i].name); o = col(o, line, 26); o = num(o, R[i].value, R[i].dec); o = put(o, " "); o = put(o, R[i].unit); o = put(o, "\n"); }
    if (dhrys) o = put(o, "\nThe score goes by the Dhrystones of SysInfo. Dhrystones 2.1 are there to compare with xSysInfo.\n");
    if (known.drives) { o = put(o, "\nHard drives\n"); for (i = 0; i < known.drives; i++) { struct drive *d = &known.drive[i]; if (!d->read) continue; line = o; o = put(o, d->name); o = put(o, " "); o = put(o, d->dev); o = put(o, " "); o = num(o, d->unit, 0); o = col(o, line, 34); o = put(o, "read "); o = num(o, d->read, 0); if (d->write) { o = put(o, ", write "); o = num(o, d->write, 0); } o = put(o, d->fast ? " KB/s, into fast memory\n" : " KB/s, into chip memory\n"); } }
#ifndef DEBUGDISK
    if (dhrys) { qrfill(); o = put(o, "\nFor the world ranking, open this address:\n"); o = put(o, qrtext); o = put(o, "\n"); } 
#else
    o = put(o, "\nA test build: its results are not for the world ranking.\n"); if (dend != dbg) { o = put(o, "\n===== DEBUG =====\n"); o = put(o, dbg); }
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
        saving.buffer = chip + 0x34000; hush(); bw(); sync(); was = STEPS && overclocked ? tfnow() : 0; if (was) tfset(0); borrow(); if (was) tfset(was); sputs("#W "); put(put(put(l, say_[saving.result]), saving.result ? "" : ": "), saving.result ? "" : saving.name); sputs(l); sputs("\r\n");
        box(16, 146, 600, 8, PANEL); big2(32, 150, say_[saving.result], saving.result ? HOT : GOLD, 2);
        if (!saving.result) { put(put(l, "The file is called "), saving.name); txt(32, 174, l, INK); if (!hosted) txt(32, 186, "You can take the disk out now.", SOFT); }
        else if (saving.result == S_FORMAT) txt(32, 174, "It has to be an 880 KB disk formatted by Workbench, without DirCache.", INK); else if (saving.result == S_FAILED) txt(32, 174, "What is on the disk has not been changed, as far as can be told.", INK); else txt(32, 174, "Nothing was written.", INK);
        txt(24, 243, "CLICK, FIRE, RETURN: AGAIN", INK); right(616, 243, "RIGHT BUTTON, ESC: MENU", INK); released();
        for (;;) { u32 f = frames; while (frames == f) ; e = input(); if (e & (I_GO | I_BACK)) break; } if (e & I_BACK) break;
    }
    released();
}
