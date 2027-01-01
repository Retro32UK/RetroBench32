/* SPDX-License-Identifier: GPL-3.0-or-later
   What is there while the system still is: memory, expansion boards, hard drives and how fast they are. Called from the boot block.
   Nothing on a drive is ever changed: it is read, and only if somebody holds the right button when asked to, what has just been
   read (twice, and the same both times) is written back to the very place it came from, and compared again. No file system is
   involved, no file is made and no free space is needed or used. */
#include "bench.h"
#include "sys.h"
struct boot { u32 f[13]; u32 speed; const char *name; u32 hosted; int (*all)(int, s32); };        /* hosted: started as a program, with file systems in use */
struct io { u32 succ, pred; u8 type, pri; char *nm; u32 port; u16 len; u32 device, unit; u16 command; u8 flags; s8 error; u32 actual, length; void *data; u32 offset; u32 more[4]; } __attribute__((packed, aligned(2)));
static s32 call(u32 sys, int off, u32 d0_, u32 d1_, void *a0_, void *a1_) {
    register u32 d0 __asm__("d0") = d0_; register u32 d1 __asm__("d1") = d1_; register void *a0 __asm__("a0") = a0_; register void *a1 __asm__("a1") = a1_; register void *a2 __asm__("a2") = (void *)(sys + off);
    __asm__ volatile("move.l %%a6,-(%%sp)\n move.l %5,%%a6\n jsr (%4)\n move.l (%%sp)+,%%a6" : "+d"(d0), "+d"(d1), "+a"(a0), "+a"(a1) : "a"(a2), "d"(sys) : "memory", "cc"); return d0;
}

#define L(p) (*(u32 *)(p))
#define PIECE 65536UL
struct known known; static u32 exec; static struct io tio; static const struct io *mine; static u8 *plane;
extern void hdsmall(u8 *plane, int x, int y, const char *s);
static char *say(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }
static char *dec(char *o, u32 v) { char t[12]; int n = 0; do t[n++] = '0' + v % 10; while (v /= 10); while (n) *o++ = t[--n]; *o = 0; return o; }
static int differ(const u8 *a, const u8 *b, u32 n) { const u32 *p = (const u32 *)a, *q = (const u32 *)b; for (n >>= 2; n; n--) if (*p++ != *q++) return 1; return 0; }
static int same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void setio(struct io *io, int len) { int k; for (k = 0; k < (int)sizeof *io; k++) ((u8 *)io)[k] = 0; io->port = mine->port; io->type = 5; io->len = len; }
static int doio(struct io *io, int cmd) { io->command = cmd; io->flags = 0; return call(exec, -456, 0, 0, 0, io) & 0xff; }
/* microseconds, from timer.device; good for an hour */
static u32 us(void) { doio(&tio, 10); return tio.actual * 1000000UL + tio.length; }
/* a piece of a drive. Beyond 4 GB only with the commands made for that: the older ones would come out somewhere else */
static int rw(struct io *io, int write, u32 block, int shift, u8 *data) {
    u32 hi = shift ? block >> (32 - shift) : 0; io->length = PIECE; io->data = data; io->offset = block << shift; io->actual = hi;
    if (doio(io, hi ? (write ? 25 : 24) : write ? 3 : 2)) return 1; return io->actual != PIECE;
}
static u32 kbs(u32 kb, u32 t) { t /= 1000; return t ? kb * 1000 / t : 0; }        /* kb: up to 4 million */
static void flushcache(void) { if (*(u16 *)(exec + 20) >= 37) call(exec, -636, 0, 0, 0, 0); }

/* write back what is there. Returns how it went. The last of the partition: least likely to be in use, not that it matters */
static int rewrite(struct io *io, struct drive *d, u32 start, u32 blocks, int shift, u8 *a, u8 *b) {
    const u32 step = PIECE >> shift; u32 at, kb = 0, t = 0, u; int k, r = W_DONE; if (blocks < step * 64) return W_NOTHERE;
    if (!doio(io, 15) && io->actual) return W_PROTECTED;
    for (at = start + blocks - step * 48, k = 0; k < 48 && t < 1000000; k++, at += step) {
        if (shift && at >> (32 - shift) != (at + step - 1) >> (32 - shift)) continue;      /* not across the 4 GB */
        if (rw(io, 0, at, shift, a)) return W_NOTHERE; for (u = 0; u < PIECE / 4; u++) ((u32 *)b)[u] = ~((u32 *)a)[u]; flushcache();
        if (rw(io, 0, at, shift, b)) return W_NOTHERE; flushcache(); if (differ(a, b, PIECE)) return W_UNSURE;      /* it does not read the same twice: not to be touched */
        u = us(); if (rw(io, 1, at, shift, a)) { u8 e = io->error; if (!rw(io, 0, at, shift, b) && differ(a, b, PIECE)) rw(io, 1, at, shift, a); return e == 28 ? W_PROTECTED : W_FAILED; } if (k == 47) doio(io, 4); t += us() - u; kb += PIECE >> 10;
        for (u = 0; u < PIECE / 4; u++) ((u32 *)b)[u] = ~((u32 *)a)[u]; flushcache(); if (rw(io, 0, at, shift, b)) return W_FAILED; flushcache();
        if (differ(a, b, PIECE)) { rw(io, 1, at, shift, a); return W_FAILED; }
    }
    u = us(); doio(io, 4); t += us() - u; d->write = kbs(kb, t); return kb ? r : W_NOTHERE;
}
/* --- which memory a drive is read into. The system lets it write straight into a program's memory if the partition's Mask allows it, and so do we. But a Zorro II
   controller with DMA has 24 address lines: what is meant for memory beyond 16 MB ends up at the same place within the first 16. So such memory is first asked for
   where that place is our own chip buffer (AllocAbs). Before a drive is measured, or written, one piece is read that way: if anything arrives in the chip buffer, or
   it is not what is read into the chip buffer afterwards, the drive keeps to memory that every controller reaches */
static int zorro2(void) { int i; for (i = 0; i < known.boards; i++) if ((known.board[i].type & 0xe0) == 0xc0) return 1; return known.boards == MAXBOARDS; }     /* a Zorro II card that is not memory */
static u32 typeofmem(void *p) { return call(exec, -534, 0, 0, 0, p); }
static u8 *farmem(u8 *low) {
    int i; u32 p, f; for (i = 0; i < known.mems; i++) if (!(known.mem[i].attr & 2)) for (f = known.mem[i].lower & 0xff000000; f < known.mem[i].upper; f += 0x1000000) {
        if (f && f + (u32)low >= known.mem[i].lower && f + (u32)low + PIECE * 2 <= known.mem[i].upper && (p = call(exec, -204, PIECE * 2, 0, 0, (void *)(f + (u32)low)))) { if (p == f + (u32)low) return (u8 *)p; call(exec, -210, PIECE * 2, 0, 0, (void *)p); } if (f == 0xff000000) break; }
    if (!(p = call(exec, -198, PIECE * 2, 4, 0, 0))) return 0; if (p + PIECE * 2 <= 0x1000000 || !zorro2()) return (u8 *)p; call(exec, -210, PIECE * 2, 0, 0, (void *)p); return 0;
}
static int covered(u32 mask, u8 *a) { return !mask || !(((u32)a | ((u32)a + PIECE * 2 - 1)) & ~mask & ~3UL); }
static int reaches(struct io *io, u32 at, int shift, u8 *a, u8 *low) {
    u32 i; int ok; for (i = 0; i < PIECE / 2; i++) ((u32 *)low)[i] = 0xa5c3965a, ((u32 *)a)[i] = 0x5a3c69a5; flushcache();
    if (rw(io, 0, at, shift, a)) return 0; flushcache(); for (i = 0; i < PIECE / 2; i++) if (((u32 *)low)[i] != 0xa5c3965a) return 0;
    ok = !rw(io, 0, at, shift, low); flushcache(); return ok && !differ(a, low, PIECE);
}
static void measure(struct drive *d, u32 start, u32 blocks, int shift, u32 mask, int write, u8 *far, u8 *a, u8 *chipbuf) {          /* far: memory to be tried first, if any */
    struct io io; u8 *b; u32 t, u = 0, kb = 0, at = start, step = PIECE >> shift; setio(&io, sizeof io);
    if (call(exec, -444, d->unit, 0, d->dev, &io) & 0xff) return;
    if (!doio(&io, 14) && io.actual) { call(exec, -450, 0, 0, 0, &io); return; }          /* nothing in it */
    if (far && covered(mask, far) && reaches(&io, at, shift, far, chipbuf)) a = far; else if (!covered(mask, a)) a = chipbuf; b = a + PIECE; d->fast = !(typeofmem(a) & 2);
    if (!rw(&io, 0, at, shift, a)) { d->answers = 1; at += step;
        t = us(); while (u < 1000000 && kb < 65536 && (!blocks || at + step <= start + blocks)) { if (rw(&io, 0, at, shift, a)) break; at += step; kb += PIECE >> 10; u = us() - t; }
        d->read = kbs(kb, u); if (write) d->wrote = rewrite(&io, d, start, blocks, shift, a, b); }
    call(exec, -450, 0, 0, 0, &io);
}
static int right(void) { return !(*(volatile u16 *)0xdff016 & 0x400); }
static void screenon(u8 *chip) {
    u16 *c = (u16 *)(chip + 0x2800); u32 *p = (u32 *)plane; int i; for (i = 0; i < 80 * 256 / 4; i++) p[i] = 0;
#define MV(r, v) *c++ = r, *c++ = v
    MV(0x8e, 0x2c81); MV(0x90, 0x2cc1); MV(0x92, 0x3c); MV(0x94, 0xd4); MV(0x102, 0); MV(0x104, 0); MV(0x108, 0); MV(0x10a, 0); MV(0x1fc, 0); MV(0x106, 0x0c00); MV(0xe0, (u32)plane >> 16); MV(0xe2, (u32)plane); MV(0x180, 0x113); MV(0x182, 0xdef); MV(0x100, 0x9200); *c++ = 0xffff; *c++ = 0xfffe;
    *(volatile u32 *)0xdff080 = (u32)(chip + 0x2800); *(volatile u16 *)0xdff088 = 0; *(volatile u16 *)0xdff096 = 0x0020; *(volatile u16 *)0xdff096 = 0x8380;
}
static int resource(const char *n) { return call(exec, -498, 0, 0, 0, (void *)n) != 0; }
static void inventory(u32 expansion) {
    struct mem *m = known.mem; u32 n; struct io io; int i; char *p;
    known.execver = *(u16 *)(exec + 20); known.execrev = *(u16 *)(exec + 34); known.clock = resource("battclock.resource");
    call(exec, -132, 0, 0, 0, 0); for (n = L(exec + 322); L(n) && known.mems < MAXMEMS; n = L(n), m++, known.mems++) { m->attr = *(u16 *)(n + 14); m->lower = L(n + 20); m->upper = L(n + 24); m->free = L(n + 28); }
    for (n = L(exec + 350); L(n); n = L(n)) if ((p = *(char **)(n + 10))) { if (same(p, "cdtv.device")) known.cdtv = 1; if (same(p, "cd.device")) known.cd32 = 1; } call(exec, -138, 0, 0, 0, 0);
    if (expansion) for (n = 0; (n = call(expansion, -72, 0xffffffff, 0xffffffff, (void *)n, 0)) && known.boards < MAXBOARDS; ) { struct board *b = &known.board[known.boards++]; b->type = *(u8 *)(n + 16); b->product = *(u8 *)(n + 17); b->maker = *(u16 *)(n + 20); b->addr = L(n + 32); b->size = L(n + 36); }
    /* not by opening them: that takes chip memory for each, and Kickstart 1.3 falls over if there is none left */
    n = call(exec, -498, 0, 0, 0, "disk.resource"); if (n) for (i = 0; i < 4; i++) if (!call(n, -30, i, 0, 0, 0)) known.floppies++;
}
/* emulators and PiStorm cards that tell of themselves. One that does not is not found: then it says nothing, rather than something wrong.
   WinUAE, FS-UAE and Amiberry: a resource, their devices, or the entry for programs at $F0FF60. Copperline: its own cards. Emu68 on a PiStorm: the
   resource with the Pi's device tree, or counters no Motorola processor has (main.c); the older software for it: a card and a device of its own */
static int listed(int list, const char *n) { u32 p; int hit = 0; call(exec, -132, 0, 0, 0, 0); for (p = L(exec + list); L(p); p = L(p)) if (L(p + 10) && same(*(char **)(p + 10), n)) hit = 1; call(exec, -138, 0, 0, 0, 0); return hit; }
static int runson(void) {
    int i; if (listed(350, "bmhd.device")) return ON_PI4000;      /* Pi4000: Emu68 without an Amiga around it, the chips are emulated too. This is its own hard disk driver, always there */
    for (i = 0; i < known.boards; i++) if (known.board[i].maker == 25197 && known.board[i].product == 1) return ON_BIGMIG;      /* BigMig's hard disk card, there in every setup. Before the PiStorm: it is Emu68 too, and can have a device tree */
    for (i = 0; i < known.boards; i++) { if (known.board[i].maker == 5192 && known.board[i].product > 1) return ON_COPPERLINE; if (known.board[i].maker == 2011 && known.board[i].product == 107) return ON_PISTORM; }
    if (resource("devicetree.resource") || listed(350, "pi-scsi.device") || listed(350, "brcm-sdhc.device") || listed(350, "brcm-emmc.device")) return ON_PISTORM;
    if (resource("uae.resource") || listed(378, "uae.library") || listed(350, "uaehf.device") || listed(350, "uaescsi.device") || *(volatile u16 *)0xf0ff60 == 0xa00e) return ON_UAE; return *(volatile u32 *)0xf0ff60 == 0x4eb900f0 ? ON_COPPERLINE : ON_UNKNOWN;
}
static void hostname(void) {       /* more about it: the Pi's model out of its device tree (devicetree.resource: DT_OpenKey, DT_FindProperty, DT_GetPropLen, DT_GetPropValue), the version of UAE */
    u32 r, p; int i, n = 0; const char *s = 0; char c, *to = known.host; if (known.on == ON_PI4000) to = say(to, "Pi4000"); if ((known.on == ON_PISTORM || known.on == ON_PI4000) && (r = call(exec, -498, 0, 0, 0, "devicetree.resource"))) { if ((p = call(r, -6, 0, 0, "/", 0)) && (p = call(r, -24, 0, 0, (void *)p, "model"))) { n = call(r, -36, 0, 0, (void *)p, 0); s = (const char *)call(r, -48, 0, 0, (void *)p, 0); if (known.on == ON_PI4000) { *to++ = ' '; if (n > 13 && s[0] == 'R' && s[9] == ' ' && s[10] == 'P') { s += 13; n -= 13; } } } }      /* without "Raspberry Pi ", there is not room for all of it */
    else if (known.on == ON_UAE && (r = call(exec, -498, 0, 0, 0, "uae.resource"))) { s = *(const char **)(r + 24); n = 39; if (!s) return; if (s[0] == 'U' && s[4] == 'r') { char *o = say(known.host, "UAE "); s += 13; for (i = 0; i < 12 && ((c = s[i]) == '.' || (c >= '0' && c <= '9')); i++) *o++ = c; *o = 0; return; } }
    if (s) for (i = 0; to < known.host + 39 && i < n && s[i]; i++) *to++ = s[i] >= 32 && s[i] < 127 ? s[i] : '-';
}
static int isnode(u32 p) { return p > 1024 && !(p & 1); }
static int disk(const char *n) { for (; *n; n++) { char a = n[0] | 32, b = n[1] ? n[1] | 32 : 0, c = b && n[2] ? n[2] | 32 : 0; if ((a == 's' && b == 'c' && c == 's') || (a == 'i' && b == 'd' && c == 'e') || (a == 'a' && b == 't' && c == 'a') || (a == 'n' && b == 'v' && c == 'm') || (a == 'u' && b == 'a' && c == 'e')) return 1; } return 0; }

struct where where[MAXDRIVES];
#include "save.c"
void hd(struct boot *b, u32 sys, const struct io *own) {
    const char *name[8]; char l[90], *o; int n = 0, i, k, unit, write = 0, y, v2 = *(u16 *)(sys + 20) >= 37; u32 node, cache = 0, expansion; u8 *mem, *far = 0, *low = *(u8 **)b + 0x10000; struct io io;
    exec = sys; mine = own; saving.all = b->hosted ? b->all : 0; plane = *(u8 **)b + 0x30000; b->speed = 0; b->name = 0; for (i = 0; i < (int)sizeof known; i++) ((u8 *)&known)[i] = 0;
    expansion = call(sys, -552, 0, 0, 0, "expansion.library"); inventory(expansion); known.on = runson(); hostname(); setio(&tio, 40); if (call(sys, -444, 0, 0, "timer.device", &tio) & 0xff) return;
    /* the partitions the system would start from: whatever is no floppy */
    if (expansion) for (node = L(expansion + 74); isnode(node) && L(node) && known.drives < MAXDRIVES; node = L(node)) {
        struct drive *d = &known.drive[known.drives]; u32 dn = L(node + 16), f, e; u8 *s; int len, dup = 0; if (!isnode(dn)) continue; f = L(dn + 28); if (f < 64 || f > 0x3fffffff) continue; f <<= 2; e = L(f + 8) << 2; s = (u8 *)(L(f + 4) << 2); if (e < 1024 || (u32)s < 1024) continue;
        len = *s++; for (i = 0; i < len && i < 19 && s[i]; i++) d->dev[i] = s[i]; d->dev[i] = 0; if (same(d->dev, "trackdisk.device") || !d->dev[0]) continue;
        s = (u8 *)(L(dn + 40) << 2); len = *s++; for (i = 0; i < len && i < 8; i++) d->name[i] = s[i] >= 32 && s[i] < 127 ? s[i] : '?'; d->name[i++] = ':'; d->name[i] = 0; if (d->name[0] == 'D' && d->name[1] == 'F' && d->name[3] == ':') continue;
        if (L(f) > 255 || L(e) < 10) continue; d->unit = L(f); { u32 sector = L(e + 4) << 2, track = L(e + 12) * L(e + 20); for (k = 0; k < 16 && 1UL << k != sector; k++) ; if (k < 9 || k > 13 || !track || L(e + 40) < L(e + 36)) continue;
            where[known.drives].shift = k; where[known.drives].start = L(e + 36) * track; where[known.drives].blocks = (L(e + 40) - L(e + 36) + 1) * track; where[known.drives].mask = L(e) >= 14 ? L(e + 56) : 0; where[known.drives].near = L(e) >= 12 && L(e + 48) & 0x202; d->mb = where[known.drives].blocks >> (20 - k); }
        for (i = 0; i < known.drives; i++) if (same(known.drive[i].name, d->name)) dup = 1; if (dup) continue;
        if (same(d->dev, "carddisk.device")) { int gone; setio(&io, sizeof io); if (call(sys, -444, d->unit, 0, d->dev, &io) & 0xff) continue; gone = doio(&io, 14) || io.actual; call(sys, -450, 0, 0, 0, &io); if (gone) continue; }      /* the card slot of an A600 or A1200, with nothing in it */
        d->parted = 1; known.drives++;
    }
    call(sys, -132, 0, 0, 0, 0); for (node = L(sys + 350); L(node); node = L(node)) if (n < 8 && *(char **)(node + 10) && disk(*(char **)(node + 10))) name[n++] = *(char **)(node + 10); call(sys, -138, 0, 0, 0, 0);
    /* and the drives that have none */
    for (i = 0; i < n; i++) for (unit = 0; unit < 7 && known.drives < MAXDRIVES; unit++) { struct drive *d = &known.drive[known.drives]; int had = 0;
        for (k = 0; k < known.drives; k++) if (known.drive[k].unit == unit && same(known.drive[k].dev, name[i])) had = 1; if (had) continue;
        setio(&io, sizeof io); if (call(sys, -444, unit, 0, (void *)name[i], &io) & 0xff) continue; call(sys, -450, 0, 0, 0, &io); for (k = 0; k < 19 && name[i][k]; k++) d->dev[k] = name[i][k]; d->dev[k] = 0; d->name[0] = '-'; d->name[1] = 0; d->unit = unit; d->parted = 0; where[known.drives].shift = 9; where[known.drives].start = where[known.drives].blocks = where[known.drives].mask = 0; where[known.drives].near = 0; known.drives++; }
    if (known.drives) {
        mem = (u8 *)(v2 ? call(sys, -198, PIECE * 2, 0x200, 0, 0) : 0); if (!mem) mem = low; if (v2) far = farmem(low);        /* what every controller reaches, and what only most do. Kickstart 1.3 cannot empty the caches: chip memory */
        if (v2) cache = call(sys, -648, 0x11, 0x11, 0, 0);      /* instruction cache on, as Workbench would have it */
        screenon(*(u8 **)b); hdsmall(plane, 4, 16, "RETROBENCH32: HARD DRIVES"); hdsmall(plane, 4, 32, b->hosted ? "Only reading is measured, nothing is written." : "To measure READING only: just wait, or press the left button."); if (b->hosted) hdsmall(plane, 4, 44, "The drives are in use here: start from the disk to measure writing.");
        for (k = i = 0; i < known.drives; i++) k |= known.drive[i].parted;
        if (k && !b->hosted) { u32 t; int held = 0, loose = 0; hdsmall(plane, 4, 44, "To measure WRITING as well: hold the RIGHT button for two seconds.");
            hdsmall(plane, 4, 60, "Your files are safe: what is written is exactly what was just read from the"); hdsmall(plane, 4, 70, "same place, and it is checked. No files are made, no free space is needed."); hdsmall(plane, 4, 80, "But do not switch off while it says WRITING.");
            *(volatile u16 *)0xdff034 = 0xff00; t = us(); while (us() - t < 8000000 || (held && loose)) { u32 w = us(); while (us() - w < 50000) ; if (right()) { if (loose && ++held > 36) { write = 1; break; } } else loose = 1, held = 0; if (!(*(volatile u8 *)0xbfe001 & 0x40)) break; } }
        for (i = y = 0; i < known.drives; i++) { struct drive *d = &known.drive[i]; o = say(l, d->parted ? d->name : "(no partition)"); o = say(o, "  "); o = say(o, d->dev); o = say(o, " unit "); o = dec(o, d->unit); hdsmall(plane, 4, 100 + y * 11, l); hdsmall(plane, 50, 100 + y * 11, write && d->parted ? "reading and WRITING" : "reading");
            measure(d, where[i].start, where[i].blocks, where[i].shift, where[i].mask, write && d->parted, where[i].near ? 0 : far, mem, low); for (k = 50 ; k < 78; k++) { int j; for (j = 0; j < 8; j++) plane[(100 + y * 11 + j) * 80 + k] = 0; }
            if (!d->answers && !d->parted) { for (k = 0; k < 8 * 80; k++) plane[(100 + y * 11) * 80 + k] = 0; for (k = i; k < known.drives - 1; k++) known.drive[k] = known.drive[k + 1], where[k] = where[k + 1]; known.drives--; i--; continue; }        /* nothing there */
            if (d->read) { o = dec(l, d->read); o = say(o, " KB/s"); if (d->write) { o = say(o, ", write "); o = dec(o, d->write); say(o, " KB/s"); } } else say(l, "no answer"); hdsmall(plane, 50, 100 + y * 11, l); y++; if (d->read > b->speed) b->speed = d->read, b->name = d->dev; }
        if (far) call(sys, -210, PIECE * 2, 0, 0, far); if (mem != low) call(sys, -210, PIECE * 2, 0, 0, mem);
        if (v2) call(sys, -648, cache, 0x11, 0, 0); { u32 w = us(); while (us() - w < 1000000) ; }
    }
    known.done = 1 + write;
}
