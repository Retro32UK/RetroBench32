/* SPDX-License-Identifier: GPL-3.0-or-later
   The version for a hard drive: a program for the CLI or an icon, with all that is on the disk behind it in the same file. It goes the way of the
   boot block from here: it gives load.c what that gets there. It ends only if somebody does not want to start, or if something is missing;
   afterwards the way back is a restart. File systems are in use here, so before the system goes they are asked to write what they still have
   (quiet), and writing to drives is not measured. */
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16; typedef unsigned long u32; typedef long s32;
#define L(p) (*(u32 *)(p))
struct start { u8 *chip; void *io; u32 freechip, freefast; };
extern s32 lib(u32 base, int off, const u32 *regs);        /* host part of load.s: d0-d3, a0-a3 */
extern u32 swallow; extern volatile u32 overlay[];
u32 dosbase, hostfile; static u32 sys, gfx, intui, port[9], packets[10], io[16], input[16], handler[6]; static struct start st;
struct itext { u8 front, back, mode, pad; s16 x, y; void *font; const char *s; struct itext *next; };
static struct itext line[6]; static char name[140];
static struct { u32 msg[5]; u32 link, port; s32 type, res1, res2, arg[7]; } pkt[32];
static s32 ex(int off, u32 d0, u32 d1, const void *a0, const void *a1) { u32 r[8] = { d0, d1, 0, 0, (u32)a0, (u32)a1, 0, 0 }; return lib(sys, off, r); }
static s32 dos(int off, u32 d1, u32 d2, u32 d3) { u32 r[8] = { 0, d1, d2, d3, 0, 0, 0, 0 }; return lib(dosbase, off, r); }
static u32 open_(const char *n) { return ex(-552, 0, 0, 0, n); }
static int ask(const char *const *t, const char *yes, const char *no) {        /* AutoRequest: the one that every Kickstart has */
    int i, n = 0; struct itext *y = line + 4, *z = line + 5; u32 r[8]; for (i = 0; i < 6; i++) { line[i].front = 0; line[i].back = 1; line[i].mode = 0; line[i].x = 12; line[i].y = 8 + i * 11; line[i].font = 0; line[i].next = 0; }
    for (; n < 4 && t[n]; n++) { line[n].s = t[n]; if (n) line[n - 1].next = line + n; } y->s = yes; z->s = no; y->x = z->x = 6; y->y = z->y = 3;
    r[0] = r[1] = 0; r[2] = 540; r[3] = 100; r[4] = 0; r[5] = (u32)line; r[6] = yes ? (u32)y : 0; r[7] = (u32)z; return intui ? lib(intui, -348, r) & 0xffff : 0;
}
static void tell(const char *a, const char *b, const char *c) { const char *t[4]; t[0] = a; t[1] = b; t[2] = c; t[3] = 0; ask(t, 0, "OK"); }
static int whole(void) { dos(-66, hostfile, 0, 1); return dos(-66, hostfile, BOOTLOAD, -1) == HOSTSIZE; }
static int ours(const char *n) {       /* the file with everything in it, and all of it */
    if (!(hostfile = dos(-30, (u32)n, 1005, 0))) return 0; if (whole()) return 1; dos(-36, hostfile, 0, 0); hostfile = 0; return 0;
}
static char *add(char *o, const char *s) { while (*s && o < name + 138) *o++ = *s++; *o = 0; return o; }
static void makeport(u32 *p, u32 task) { p[2] = 4UL << 24; ((u8 *)p)[8] = 4; ((u8 *)p)[15] = ex(-330, -1, 0, 0, 0); *(u32 *)((u8 *)p + 16) = task; *(u32 *)((u8 *)p + 20) = (u32)p + 24; *(u32 *)((u8 *)p + 24) = 0; *(u32 *)((u8 *)p + 28) = (u32)p + 20; ((u8 *)p)[32] = 5; }
static void *makeio(u32 *i) { ((u8 *)i)[8] = 5; *(u32 *)((u8 *)i + 14) = (u32)port; *(u16 *)((u8 *)i + 18) = 48; return i; }
static int enough(void) {      /* the pieces that load.c takes later */
    static const u32 size[3] = { CHIPSIZE + 16, MAINSIZE + 16, ASSETSIZE + 16 }; u32 p[3]; int i, ok = 1; for (i = 0; i < 3; i++) if (!(p[i] = ex(-198, size[i], i ? 0 : 2, 0, 0))) ok = 0; for (i = 0; i < 3; i++) if (p[i]) ex(-210, size[i], 0, 0, (void *)p[i]); return ok;
}
struct start *host(u32 exec, const char *args, u32 length) {
    u32 me, message = 0, cli, i, now = 0, p; const char *t[5]; int found = 0; sys = exec; me = ex(-294, 0, 0, 0, 0); cli = L(me + 172); dosbase = open_("dos.library"); gfx = open_("graphics.library"); intui = open_("intuition.library");
    if (!cli) { ex(-384, 0, 0, (void *)(me + 92), 0); message = ex(-372, 0, 0, (void *)(me + 92), 0); }
    if (!dosbase || !gfx || !intui) goto out;
    if (message) { u32 w = L(message + 36); if (w) { dos(-126, L(w), 0, 0); if (!overlay[1]) found = ours((char *)L(w + 4)); } }
    else {
        for (i = 0; i + 2 < length; i++) if ((args[i] | 32) == 'n' && (args[i + 1] | 32) == 'o' && (args[i + 2] | 32) == 'w') now = 1;
    }
    if (!message && !overlay[1]) {
        const u8 *b = (u8 *)(L((cli << 2) + 16) << 2); char full[100], *leaf = full; int n = *b++; if (n > 98) n = 98; for (i = 0; i < n; i++) { full[i] = b[i]; if (b[i] == '/' || b[i] == ':') leaf = full + i + 1; } full[n] = 0;
        if (*(u16 *)(dosbase + 20) >= 36) { add(add(name, "PROGDIR:"), leaf); found = ours(name); } if (!found) found = ours(full); if (!found) { add(add(name, "C:"), leaf); found = ours(name); }
    }
    if (!found && (hostfile = overlay[1])) found = whole();
    if (!found) { tell("RetroBench32 cannot read its own file,", "or a part of it is missing.", "Please copy it here again."); goto out; }
    if (!enough()) { tell("Not enough free memory. Needed: 256 KB of", "chip memory in one piece, and 640 KB more.", "Close programs, or start from the disk."); goto close; }
    t[0] = "RetroBench32 takes over the whole Amiga."; t[1] = "Save your work in other programs first."; t[2] = "To come back: CTRL and both Amiga keys."; t[3] = 0; if (!now && !ask(t, "Start", "Cancel")) goto close;
    makeport(port, me); makeport(packets, me); st.freechip = ex(-216, 2, 2, 0, 0); st.freechip = ex(-216, 0, 2, 0, 0); st.freefast = ex(-216, 0, 4, 0, 0);
    if (!(p = ex(-198, CHIPSIZE + 16, 0x10002, 0, 0))) goto close; st.chip = (u8 *)((p + 7) & ~7UL); st.io = makeio(io);
    /* clicks and keys are ours from here on, not those of a Workbench that nobody sees */
    makeio(input); if (!(ex(-444, 0, 0, "input.device", input) & 0xff)) { ((u8 *)handler)[8] = 2; ((u8 *)handler)[9] = 120; *(u32 *)((u8 *)handler + 18) = (u32)&swallow; *(u16 *)((u8 *)input + 28) = 9; *(u32 *)((u8 *)input + 40) = (u32)handler; ex(-456, 0, 0, 0, input); }
    { u32 r[8] = { 0 }; lib(gfx, -222, r); lib(gfx, -270, r); lib(gfx, -270, r); *(volatile u16 *)0xdff1dc = *(u16 *)(gfx + 206) & 4 ? 0x20 : 0; }
    return &st;
close: if (hostfile != overlay[1]) dos(-36, hostfile, 0, 0);
out: if (message) { ex(-132, 0, 0, 0, 0); ex(-378, 0, 0, 0, (void *)message); } return 0;
}
/* every file system writes what it has not yet written, and then takes nothing more. One that does not answer is not waited for longer than ten seconds */
int all(int type, s32 arg) {       /* returns how many have not answered. Their packets stay theirs: from then on nothing more is asked */
    static int stuck; u32 n = 0, k, d, sent; if (stuck) return stuck; ex(-132, 0, 0, 0, 0); d = L(L(dosbase + 34) + 24) << 2; d = L(d + 4) << 2;
    for (; d && n < 32; d = L(d) << 2) { u32 task = L(d + 8), f = L(d + 28), e; if (L(d + 4) || !task || f < 64 || f > 0x3fffffff) continue; f <<= 2; e = L(f + 8); if (L(f) > 0xffff || e < 64 || e > 0x3fffffff || L(e << 2) < 10 || L(e << 2) > 64) continue; for (k = 0; k < n; k++) if (pkt[k].arg[6] == task) break; if (k < n) continue;
        for (k = 0; k < sizeof pkt[0] / 4; k++) ((u32 *)&pkt[n])[k] = 0; *(u32 *)((u8 *)&pkt[n] + 10) = (u32)&pkt[n].link; *(u32 *)((u8 *)&pkt[n] + 14) = (u32)packets; *(u16 *)((u8 *)&pkt[n] + 18) = sizeof pkt[0]; ((u8 *)&pkt[n])[8] = 5;
        pkt[n].link = (u32)&pkt[n]; pkt[n].port = (u32)packets; pkt[n].type = type; pkt[n].arg[0] = arg; pkt[n].arg[6] = task; n++; }
    ex(-138, 0, 0, 0, 0); for (k = 0; k < n; k++) ex(-366, 0, 0, (void *)pkt[k].arg[6], &pkt[k]);
    for (sent = n, k = 0; sent && k < 100; ) { if (ex(-372, 0, 0, packets, 0)) sent--; else dos(-198, 5, 0, 0), k++; } return stuck = sent;
}
void quiet(void) { all(27, 0); all(31, -1); dos(-198, 75, 0, 0); }
s32 hostread(void *to, u32 n) { return dos(-42, hostfile, (u32)to, n); }
void hostclose(void) { dos(-36, hostfile, 0, 0); }
