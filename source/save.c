/* SPDX-License-Identifier: GPL-3.0-or-later
   Saves the results as a text file, if somebody asks for it. Included by hd.c; the system is there again while this runs (glue.s, borrow).
   Started as a program: AmigaDOS makes the file, in the drawer it was started from. Started from the disk there is no AmigaDOS yet: then it goes on
   a formatted floppy disk with free space. Only blocks that are free are written, and read again, before the disk's directory learns of the file.
   A file that is there is never replaced, and whatever looks odd is left alone. */
#include "save.h"
struct saving saving;
static u32 dosb;
static s32 dos(int off, u32 d1_, u32 d2_, u32 d3_) {
    register u32 d0 __asm__("d0") = off; register u32 d1 __asm__("d1") = d1_; register u32 d2 __asm__("d2") = d2_; register u32 d3 __asm__("d3") = d3_; register u32 a0 __asm__("a0") = dosb;
    __asm__ volatile("move.l %%a6,-(%%sp)\n move.l %%a0,%%a6\n jsr (%%a6,%%d0.l)\n move.l (%%sp)+,%%a6" : "+d"(d0), "+d"(d1), "+a"(a0) : "d"(d2), "d"(d3) : "a1", "memory", "cc"); return d0;
}
static void setname(int n) { char *o = say(saving.name, "RetroBench32-"); o = dec(o, n); say(o, ".txt"); }
/* the two CIAs: their interrupts as the system wants them. What ran out in the meantime is reported now */
static void cias(void) {
    static const char *const nm[2] = { "ciaa.resource", "ciab.resource" }; static volatile u8 *const icr[2] = { (u8 *)0xbfed01, (u8 *)0xbfdd00 }; int i;
    for (i = 0; i < 2; i++) { u32 r = call(exec, -498, 0, 0, 0, (void *)nm[i]); u8 m; if (!r) continue; m = call(r, -18, 0, 0, 0, 0) & 0x1f; *icr[i] = 0x80 | m; if (m & 3) call(r, -24, 0x80 | (m & 3), 0, 0, 0); }
}
static void pause(int n) { volatile u8 *t = (volatile u8 *)0xbfe801; while (n--) { u8 a = *t; while (*t == a) ; } }      /* pictures */
/* --- with AmigaDOS */
static int bydos(void) {
    static u32 id[9]; u32 me = call(exec, -294, 0, 0, 0, 0), window = L(me + 184), lock, f; int n, r, k; if (!(dosb = call(exec, -552, 0, 0, 0, "dos.library"))) return S_FAILED;
    if (saving.all(31, 0)) return S_FAILED; L(me + 184) = -1;       /* no requesters that nobody sees */
    for (r = S_FAILED, k = 0; k < 60; k++) {         /* a file system may have to look at its disk again first */
        if ((lock = dos(-84, (u32)"", -2, 0))) { n = dos(-114, lock, (u32)id, 0); dos(-90, lock, 0, 0); if (n && id[2] == 80) { r = S_PROTECTED; break; } if (n && id[2] == 82) { r = S_DONE; break; } } dos(-198, 10, 0, 0); }
    if (r == S_DONE && (!id[5] || id[3] < id[4] || id[3] - id[4] < saving.length / id[5] + 16)) r = S_FULL;
    if (r == S_DONE) {
        for (n = 1; n < 1000; n++) { setname(n); if (!(lock = dos(-84, (u32)saving.name, -2, 0))) break; dos(-90, lock, 0, 0); }
        if (n == 1000 || dos(-132, 0, 0, 0) != 205) r = S_FAILED;       /* only what is certainly not there */
        else if (!(f = dos(-30, (u32)saving.name, 1006, 0))) { k = dos(-132, 0, 0, 0); r = k == 214 ? S_PROTECTED : k == 221 ? S_FULL : S_FAILED; }
        else {
            s32 w = dos(-48, f, (u32)saving.text, saving.length); if (w != (s32)saving.length) r = dos(-132, 0, 0, 0) == 221 ? S_FULL : S_FAILED; dos(-36, f, 0, 0);
            if (r == S_DONE) { r = S_FAILED; if ((f = dos(-30, (u32)saving.name, 1005, 0))) { u32 i; if (dos(-42, f, (u32)saving.buffer, saving.length + 1) == (s32)saving.length) { for (i = 0; i < saving.length && saving.buffer[i] == (u8)saving.text[i]; i++) ; if (i == saving.length) r = S_DONE; } dos(-36, f, 0, 0); } }
            if (r != S_DONE) dos(-72, (u32)saving.name, 0, 0); }
    }
    L(me + 184) = window; saving.all(27, 0); saving.all(31, -1); dos(-198, 75, 0, 0); call(exec, -414, 0, 0, 0, (void *)dosb); return r;
}
/* --- without: OFS and FFS on a floppy disk of 880 KB */
#define ROOT 880
#define BLOCKS 1760
static struct io fio; static int ferror;
static int block(int cmd, u32 n, void *p) { fio.length = 512; fio.data = p; fio.offset = n * 512; if (!doio(&fio, cmd) && fio.actual == 512) return 0; ferror = (u8)fio.error; return 1; }
static u32 sum(const u32 *p) { u32 s = 0; int i; for (i = 0; i < 128; i++) s += p[i]; return s; }
static void seal(u32 *p, int at) { p[at] = 0; p[at] = -sum(p); }
static int bit(const u32 *map, u32 b) { b -= 2; return map[1 + (b >> 5)] >> (b & 31) & 1; }
static int byfloppy(void) {
    u8 *buf = saving.buffer; u32 *root = (u32 *)buf, *map = (u32 *)(buf + 512), *b = (u32 *)(buf + 1024), *again = (u32 *)(buf + 1536), at[74], where, have = 0, i, k, n, done, size; int fast, slot = 0;
    setio(&fio, sizeof fio); fio.device = mine->device; fio.unit = mine->unit; doio(&fio, 5); pause(150); doio(&fio, 5);      /* the drive has had time to notice that it is another disk */
    if (doio(&fio, 14) || fio.actual) return S_NODISK; if (doio(&fio, 15) || fio.actual) return S_PROTECTED;
    if (block(2, 0, b) || (b[0] >> 8) != 0x444f53 || (b[0] & 255) > 3) return S_FORMAT; fast = b[0] & 1; size = fast ? 512 : 488;
    if (block(2, ROOT, root) || root[0] != 2 || root[3] != 72 || root[127] != 1 || root[1] || sum(root)) return S_FORMAT; if (root[78] != 0xffffffff) return S_FORMAT;
    where = root[79]; if (where < 2 || where >= BLOCKS || where == ROOT || root[80] || block(2, where, map) || sum(map) || bit(map, ROOT) || bit(map, where)) return S_FORMAT;
    n = (saving.length + size - 1) / size; if (n > 72) return S_FAILED; for (i = 2; i < BLOCKS; i++) have += bit(map, i); if (have < n + 1) return S_FULL;
    for (k = 1; k < 100; k++) { const char *c; u32 h; setname(k); for (h = 0; saving.name[h]; h++) ; for (c = saving.name; *c; c++) h = (h * 13 + (*c >= 'a' && *c <= 'z' ? *c - 32 : *c)) & 0x7ff; slot = 6 + h % 72; if (!root[slot]) break; } if (k == 100) return S_FULL;      /* nothing at all in its place in the directory: so no file of that name either */
    for (i = ROOT, k = 0; k <= n; ) { if (++i == BLOCKS) i = 2; if (bit(map, i)) at[k++] = i; }        /* the first is the head of the file. There are enough of them */
    for (i = 0, done = 0; i <= n; i++) { for (k = 0; k < 128; k++) b[k] = 0;
        if (i < n) { u32 m = saving.length - done, h = fast ? 0 : 6; u8 *d = (u8 *)(b + h); if (m > size) m = size; for (k = 0; k < m; k++) d[k] = saving.text[done + k]; done += m;
            if (!fast) { b[0] = 8; b[1] = at[0]; b[2] = i + 1; b[3] = m; b[4] = i + 1 < n ? at[i + 2] : 0; seal(b, 5); } }
        else { const char *c = saving.name; u8 *o = (u8 *)(b + 108); b[0] = 2; b[1] = at[0]; b[2] = n; b[4] = at[1]; for (k = 0; k < n; k++) b[77 - k] = at[k + 1]; b[81] = saving.length; for (k = 105; k < 108; k++) b[k] = root[k]; while (*c) o[++o[0]] = *c++; b[125] = ROOT; b[127] = -3; seal(b, 5); }
        k = at[i < n ? i + 1 : 0]; if (block(3, k, b) || doio(&fio, 4)) return ferror == 28 ? S_PROTECTED : S_FAILED; doio(&fio, 5); if (block(2, k, again) || differ((u8 *)b, (u8 *)again, 512)) return S_FAILED; }
    for (i = 0; i <= n; i++) k = at[i] - 2, map[1 + (k >> 5)] &= ~(1UL << (k & 31)); seal(map, 0); root[slot] = at[0]; seal(root, 5);
    if (block(3, where, map) || block(3, ROOT, root) || doio(&fio, 4)) return S_FAILED; doio(&fio, 5);
    if (block(2, where, again) || differ((u8 *)map, (u8 *)again, 512) || block(2, ROOT, again) || differ((u8 *)root, (u8 *)again, 512)) return S_FAILED; return S_DONE;
}
void savefile(void) { cias(); if (saving.all) saving.result = bydos(); else { ferror = 0; saving.result = byfloppy(); fio.length = 0; doio(&fio, 9); } }
