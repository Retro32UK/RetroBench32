/* SPDX-License-Identifier: GPL-3.0-or-later
   What the loader and the start of the program write on the progress screen: 320 x 256, text in the first of its two planes. */
#define BARPLANE 0x3b000        /* from the beginning of the chip memory: two planes, up to its end */
#define BARCOP 0x3ae00
static int barkeep;      /* only what is in the way: nothing beside the text is wiped */
static void bartext(u8 *plane, int y, int size, const char *t) {        /* in the middle; size 1, 2 or 4 */
    int n = 0, i, k, r, x; u8 *p = plane + y * 40; while (t[n]) n++; if (n * size > 40) n = 40 / size; x = (40 - n * size) >> 1; if (size > 1) x &= ~1;          /* a 68000 cannot write words to odd addresses */  if (!barkeep) for (i = 0; i < 8 * size; i++) for (k = 0; k < 40; k++) if (k < x || k >= x + n * size) ((volatile u8 *)p)[i * 40 + k] = 0;      /* only what is beside it: no flicker */
    for (i = 0; i < n; i++) for (k = 0; k < 8; k++) { u8 b = BARFONT[((u8)t[i] < 32 || (u8)t[i] > 126 ? 32 : (u8)t[i]) - 32][k]; u32 w = b; if (size > 1) { w = 0; for (r = 0; r < 8; r++, b <<= 1) w = w << size | (b & 0x80 ? (1 << size) - 1 : 0); } { u8 *q = p + k * size * 40 + x + i * size; for (r = 0; r < size; r++, q += 40) { if (size == 4) *(u32 *)q = w; else if (size == 2) *(u16 *)q = w; else *q = w; } } }
}
static char *barput(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }
static char *barnum(char *o, u32 v) { char t[12]; int n = 0; do t[n++] = '0' + v % 10; while (v /= 10); while (n) *o++ = t[--n]; *o = 0; return o; }
static void barpercent(u8 *plane, int v) { char l[8]; barput(barnum(l, v), "%"); barkeep = v != 0 && v != 10 && v != 100; bartext(plane, 80, 4, l); barkeep = 0; }
#define BARLINE1 176
#define BARLINE2 190
