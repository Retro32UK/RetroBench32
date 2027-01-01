/* SPDX-License-Identifier: GPL-3.0-or-later
   All results in one QR code (ISO 18004, model 2): the page to take a photo of. Included by page.c. decode.py reads what is in it.
   Only capitals, digits and $%*+-./: are used, that takes 5.5 bits a character. Sizes 10 to 13: three lines of the screen for a square, whatever is in it. */
#define QRMAX 69
#define qrm ((u8 (*)[QRMAX])big)        /* 1 dark, 2 belongs to the frame. No test needs its memory while a page is drawn */
static u8 qrdata[432], qrec[9][30]; static int qrbits;
static void qrput(u32 v, int n) { while (n--) { if (v >> n & 1) qrdata[qrbits >> 3] |= 0x80 >> (qrbits & 7); qrbits++; } }
static void qrset(int y, int x, int dark) { if (y >= 0 && x >= 0 && y < QRMAX && x < QRMAX) qrm[y][x] = 2 | !!dark; }
static int qrletter(int c) { const char *a = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:"; int i; for (i = 0; i < 45; i++) if (a[i] == c) return i; return 40; }
static const struct { u8 version, level, ec, blocks; u16 data, room; } QR[] = { { 10, 0, 26, 5, 216, 311 }, { 11, 0, 30, 5, 254, 366 }, { 12, 0, 22, 8, 290, 419 }, { 13, 0, 22, 9, 334, 483 }, { 13, 1, 26, 4, 428, 619 } };
#define QRROOM 619
static int qrmake(const char *s) {      /* returns how many squares wide it is */
    static const u8 align[4][3] = { { 6, 28, 50 }, { 6, 30, 54 }, { 6, 32, 58 }, { 6, 34, 62 } }; static u8 ex[512], lg[256]; u8 gen[31]; int len = 0, k, i, j, b, n, x, y, up, at, size, ec, blocks, shorts, low; u32 v;
    while (s[len]) len++; for (k = 0; k < 4 && QR[k].room < len; k++) ; if (len > QR[k].room) len = QR[k].room; size = 17 + 4 * QR[k].version; ec = QR[k].ec; blocks = QR[k].blocks;
    for (i = 0; i < (int)sizeof qrdata; i++) qrdata[i] = 0; qrbits = 0; qrput(2, 4); qrput(len, 11); for (i = 0; i + 1 < len; i += 2) qrput(qrletter(s[i]) * 45 + qrletter(s[i + 1]), 11); if (i < len) qrput(qrletter(s[i]), 6);
    for (i = 0; i < 4 && qrbits < QR[k].data * 8; i++) qrbits++; qrbits = (qrbits + 7) & ~7; for (i = 0; qrbits < QR[k].data * 8; i++) qrput(i & 1 ? 0x11 : 0xec, 8);
    for (i = 0, v = 1; i < 255; i++) { ex[i] = v; lg[v] = i; v <<= 1; if (v & 256) v ^= 0x11d; } for (i = 255; i < 510; i++) ex[i] = ex[i - 255];
#define GF(a, b) ((a) && (b) ? ex[lg[a] + lg[b]] : 0)
    for (i = 0; i < ec; i++) gen[i] = 0; gen[ec - 1] = 1; for (i = 0; i < ec; i++) for (j = 0; j < ec; j++) { gen[j] = GF(gen[j], ex[i]); if (j + 1 < ec) gen[j] ^= gen[j + 1]; }
    shorts = blocks - QR[k].data % blocks; low = QR[k].data / blocks;
    for (b = at = 0; b < blocks; b++) { u8 *r = qrec[b]; for (i = 0; i < ec; i++) r[i] = 0; for (n = low + (b >= shorts); n; n--) { u8 f = qrdata[at++] ^ r[0]; for (i = 0; i < ec; i++) r[i] = (i + 1 < ec ? r[i + 1] : 0) ^ GF(gen[i], f); } }
    for (y = 0; y < QRMAX; y++) for (x = 0; x < QRMAX; x++) qrm[y][x] = 0;
    for (i = 0; i < size; i++) qrset(6, i, !(i & 1)), qrset(i, 6, !(i & 1));
    for (i = 0; i < 3; i++) { int cy = i == 1 ? size - 4 : 3, cx = i == 2 ? size - 4 : 3; for (y = -4; y <= 4; y++) for (x = -4; x <= 4; x++) { int d = y < 0 ? -y : y, e = x < 0 ? -x : x; if (e > d) d = e; if (cy + y < size && cx + x < size) qrset(cy + y, cx + x, d != 2 && d != 4); } }
    for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) { const u8 *a = align[QR[k].version - 10]; if ((i != 1 && j == 0) || (i == 0 && j == 2)) continue; for (y = -2; y <= 2; y++) for (x = -2; x <= 2; x++) qrset(a[i] + y, a[j] + x, y == -2 || y == 2 || x == -2 || x == 2 || (!x && !y)); }
    v = QR[k].level << 3; { u32 r = v; for (i = 0; i < 10; i++) r = r << 1 ^ (r >> 9) * 0x537; v = (v << 10 | r) ^ 0x5412; }       /* level, and mask 0 */
    for (i = 0; i < 15; i++) { int d = v >> i & 1; if (i < 6) qrset(i, 8, d); else if (i < 8) qrset(i + 1, 8, d); else if (i == 8) qrset(8, 7, d); else qrset(8, 14 - i, d); if (i < 8) qrset(8, size - 1 - i, d); else qrset(size - 15 + i, 8, d); } qrset(size - 8, 8, 1);
    v = QR[k].version; { u32 r = v; for (i = 0; i < 12; i++) r = r << 1 ^ (r >> 11) * 0x1f25; v = v << 12 | r; } for (i = 0; i < 18; i++) qrset(i / 3, size - 11 + i % 3, v >> i & 1), qrset(size - 11 + i % 3, i / 3, v >> i & 1);
    /* the bytes, one of each block in turn, up and down in strips of two */
    { int bit = 0, total = QR[k].data + ec * blocks, turn = 0, row = 0; u8 byte = 0; for (x = size - 1, up = 1; x > 0; x -= 2, up = !up) { if (x == 6) x--; for (n = 0; n < size; n++) for (j = 0; j < 2; j++) { int d = 0; y = up ? size - 1 - n : n; if (qrm[y][x - j]) continue;
        if (!bit && total) { total--; for (;;) { if (row <= low) { if (turn >= blocks) { turn = 0; row++; continue; } if (row == low && turn < shorts) { turn++; continue; } byte = qrdata[turn * low + (turn > shorts ? turn - shorts : 0) + row]; turn++; break; } if (turn >= blocks) { turn = 0; row++; } byte = qrec[turn++][row - low - 1]; break; } bit = 8; }
        if (bit) d = byte >> --bit & 1; qrm[y][x - j] = d ^ !((y + x - j) & 1); } } }
    return size;
}
/* what is in it: a web address, so that a telephone opens the ranking by itself. After RANK the version, the Amiga, then behind the star every result
   as two letters and its figure, DH36316MI37.90, and last ZZ and a check number, which finds slips and not cheats */
#define RANK "HTTPS://BENCH32.RETRO32.COM/R/"
static const char *const QRKEY[] = { "Clock", "CK", "Dhrystones", "DH", "Dhrystones 2.1", "XD", "MIPS", "MI", "MFLOPS", "MF", "Floppy, sequential", "FD", "Hard disk read", "HD", "Chip read", "CR", "Copy chip-chip", "CC", "Copy fast-chip", "FC", "Copy fast-fast", "FF", "Copy slow-chip", "SC", "Copy slow-slow", "SS",
    "Fast read", "FR", "Fast write", "FW", "Fast memory, random", "FL", "Fast 4 MB read", "LR", "Fast 4 MB write", "LW", "Fast 4 MB random", "LA", "Slow read", "SR", "Slow write", "SW", "Slow memory, random", "SL", "Data cache read", "DC", "Kickstart ROM read", "KR", "Unpack", "UN", "C2P 320x200", "CP", "Texture mapping", "TX", "FPU Mandelbrot", "MB", "Tunnel", "TU", "Fire", "FI",
    "Mixing 16 voices", "MX", "MP3 decoding", "MP", "MP3 busy, 30 s live", "MY", "Mono MP3, 11 kHz", "MO", "Mono MP3 busy", "MZ", "CDXL 160x96 32 COL", "GA", "CDXL 320x200 32 COL", "GB", "CDXL 320x240 32 COL", "GC", "CDXL 160x96 HAM6", "HA", "CDXL 176x144 HAM6", "HB", "CDXL 320x136 HAM6", "HC", "CDXL 320x200 HAM6", "HE", "CDXL 320x240 HAM6", "HF", "CDXL 160x96 HAM8", "JA", "CDXL 320x136 HAM8", "JB", "CDXL 320x200 HAM8", "JC", "CDXL 320x240 HAM8", "JE",
    "Blitter copy", "BC", "Bobs a second", "BO", "Filled vectors", "BV", "Blitter lines", "BL", "Copper plasma", "PL", "Bus left, no load", "BN", "Bus left, Copper", "BK", "Bus left, planes", "BP", "Bus left, sprites", "BS", "Particles a second", "PS", "Particles at 50 fps", "PF", "Particles at 60 fps", "PF",
    "3D scene", "VS", "3D flat shaded", "VF", "3D Gouraud", "VG", "3D environment map", "VE", "3D landscape", "VL", "3D TerribleFire", "VT", "RETROBENCH3D SCORE", "VV", "Ray tracing", "RT", "Path tracing", "PT", 0 };
static char qrtext[QRROOM + 1];
static char *upper(char *o, const char *s, int n) { for (; *s && n--; s++) { int c = *s >= 'a' && *s <= 'z' ? *s - 32 : *s; *o++ = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '.' ? c : '-'; } *o = 0; return o; }
static void qrfill(void) {
    /* one: a drive with three figures of ten digits takes 49. Room for 40 was too little (found by Dave, Retro32's own Qwen 35b) */
    char tail[QRROOM], *t = tail, *o = qrtext, one[64], *q; int i, k; u32 a = (u32)_image; const char *m = HW[0].is, *full; tail[0] = 0;
    o = put(o, RANK VERSION "+A"); if (m[0] == 'A') m += 6; else m = "AGA"; for (i = 0; m[i] && m[i] != ',' && i < 12; i++) if (m[i] != ' ') o = upper(o, m + i, 1);
    o = put(o, "+680"); o = num(o, cpukind == 5 ? 60 : cpukind * 10, 0); if (!cpukind) *o++ = '0'; if (fpu) *o++ = 'F'; o = put(o, "+MHZ"); o = num(o, (mhz + 5) / 10, 1); if (overclocked) o = put(o, "+OC"); if (cpukind == 5) { o = put(o, "+REV"); o = num(o, pcr() >> 8 & 255, 0); } *o++ = '+'; o = put(o, aga ? "AGA" : W16(4) & 0x2000 ? "ECS" : "OCS"); o = put(o, hz == 50 ? "+PAL+KS" : "+NTSC+KS"); { int v, r; romversion(&v, &r); o = num(o, v, 0); *o++ = '.'; o = num(o, r, 0); }
    if (known.on) o = put(o, known.on == ON_UAE ? "+EM-UAE" : known.on == ON_COPPERLINE ? "+EM-COPPERLINE" : known.on == ON_BIGMIG ? "+EM-OTHER+HOST-BIGMIG" : known.on == ON_OTHER || known.on == ON_PI4000 ? "+EM-OTHER" : "+EM-PISTORM"); if (known.host[0]) { o = put(o, "+HOST-"); o = upper(o, known.host, 30); } if (uncached) o = put(o, "+IC-OFF"); if (unsteady) o = put(o, "+UNSTEADY"); o = put(o, "+CHIP"); o = num(o, memsize(1), 0); o = put(o, "+FAST"); o = num(o, memsize(0), 0); o = put(o, a < 0x200000 ? "+IN-CHIP" : a >= 0xc00000 && a < 0xe00000 ? "+IN-SLOW" : "+IN-FAST"); o = put(o, cached > 0 ? "+DC-ON" : cached < 0 ? "+DC-OFF" : "+DC-NONE");
    /* the results, as many as there is room for: first the 3D score, without which there is no overall score. A fast Amiga has long figures: those of a
       thousand and more do without what is behind the point. Last the 4 MB of memory and xSysInfo's Dhrystones */
    full = tail + QRROOM - 26 - (o - qrtext); for (k = 1; k >= -1; k--) for (i = 0; i < nr; i++) {
        int j, dec = R[i].dec; u32 v = R[i].value; if (k != (R[i].name[0] == 'R' && R[i].name[1] == 'E') - ((R[i].name[0] == 'F' && R[i].name[5] == '4') || (R[i].name[0] == 'D' && R[i].name[11] == '2'))) continue;
        for (j = 0; QRKEY[j]; j += 2) { const char *x = QRKEY[j], *y = R[i].name; while (*x && *x == *y) x++, y++; if (!*x && !*y) break; } if (!QRKEY[j]) { sputs("#Q? "); sputs(R[i].name); sputs("\r\n"); continue; }
        { u32 w = v; int z = dec; while (z) w /= 10, z--; if (w >= 1000) v = w, dec = 0; } if (t >= full) { sputs("#Q FULL "); sputs(R[i].name); sputs("\r\n"); break; } t = put(t, QRKEY[j + 1]); t = num(t, v, dec); }
    /* cards: maker:product:KB. Drives: name:device:MB:read:write. As many as there is room for: the results come first */
    for (i = 0; i < known.boards + known.drives; i++) { int room = QRROOM - (t - tail) - (o - qrtext) - 16; if (i < known.boards) { struct board *b = &known.board[i]; q = put(one, (b->type & 0xc0) == 0x80 ? "+Z3-" : "+Z2-"); q = num(q, b->maker, 0); *q++ = ':'; q = num(q, b->product, 0); *q++ = ':'; q = num(q, b->size >> 10, 0); }
        else { struct drive *d = &known.drive[i - known.boards]; q = put(one, "+D-"); q = upper(q, d->name, 6); *q++ = ':'; q = upper(q, d->dev, 5); *q++ = ':'; q = num(q, d->mb, 0); *q++ = ':'; q = num(q, d->read, 0); *q++ = ':'; q = num(q, d->write, 0); } *q = 0; if (q - one > room) { o = put(o, "+MORE"); break; } o = put(o, one); }
    *o++ = '*'; o = put(o, tail); { u32 h = 0; for (q = qrtext + sizeof RANK - 1; q < o; q++) h = (h * 31 + (u8)*q) % 65521; o = put(o, "ZZ"); num(o, h, 0); } sputs("#Q "); sputs(qrtext); sputs("\r\n");
}
/* the overall score: 1000 is about a 68060 with FPU at 100 MHz. 40 % 3D, 30 % Dhrystones, 10 % reading memory, 20 % the FPU, which a processor without one
   gets nothing for. Memory gives 1000 at most: beyond that it would drown everything else, and no Motorola processor comes near. The ranking works out the same from the figures in the code */
static u32 overall(void) {
    int i; u32 mem = 0; for (i = 0; i < nr; i++) if (R[i].name[4] == ' ' && R[i].name[5] == 'r' && R[i].name[6] == 'e') mem = R[i].value;      /* Chip read, then Fast or Slow read if there is such memory */
    return mark3d && dhrys && mem ? (mark3d * 1850 + dhrys * 41 + (mem > 833333 ? 10000000 : mem * 12) + (fpu ? mflops * 600 : 0)) / 10000 : 0;
}
static void photo(void) {
    int n, x, y, X; char l[40], *o; txt(24, 120, "ONE MOMENT", GOLD); pagelist(1); qrfill(); n = qrmake(qrtext); header("");
#ifdef DEBUGDISK
    big2(24, 60, "TEST BUILD", GOLD, 3); big2(24, 96, VERSION, INK, 3); txt(24, 136, "Its results do not go into the world ranking,", INK); txt(24, 148, "so there is no code to scan here.", INK); txt(24, 168, "SAVE RESULTS TO DISK keeps everything in a file.", SOFT);
#else
    box(8, (256 - n * 3) / 2 - 12, n * 6 + 48, n * 3 + 24, INK); for (y = 0; y < n; y++) for (x = 0; x < n; x++) if (qrm[y][x] & 1) { int e = x; while (e < n && qrm[y][e] & 1) e++; box(32 + x * 6, (256 - n * 3) / 2 + y * 3, (e - x) * 6, 3, COOL); x = e; }
#endif
    X = 488; box(480, 0, 160, 32, 0); for (x = 0; x < 5; x++) { static const u8 col[5] = { HOT, GOLD, INK, EDGE, SOFT }; for (y = 0; y < 16; y++) box(540 + x * 14 + (16 - y), 7 + y, 10, 1, col[x]); }
    txt(X, 34, "RetroBench32 " VERSION, INK); if (unsteady) txt(X, 42, "CLOCK NOT STEADY", HOT); 
#ifndef DEBUGDISK
    txt(X, 50, "ALL YOUR RESULTS", GOLD); txt(X, 60, "ARE IN THIS CODE", GOLD); txt(X, 74, "Scan it with your", INK); txt(X, 84, "phone and join the", INK); txt(X, 94, "world ranking:", INK); txt(X, 106, "bench32.", GOLD); txt(X, 115, "     retro32.com", GOLD);
#endif
    y = 124; o = put(l, cpukind == 5 && !fpu ? "68LC060 " : cpukind == 4 && !fpu ? "68LC040 " : "680"); if (o[-1] != ' ') { o = num(o, cpukind == 5 ? 60 : cpukind * 10, 0); if (!cpukind) *o++ = '0'; *o++ = ' '; } o = num(o, (mhz + 5) / 10, 1); put(o, " MHz"); txt(X, y, l, SOFT);
#define SHORT(name, v, dec) (y += 11, txt(X, y, name, SOFT), (v) ? (void)num(l, v, dec) : (void)put(l, "-"), right(632, y, l, INK))
    SHORT("SCORE", overall(), 0); txt(X, y, "SCORE", GOLD); SHORT("Dhryst.", dhrys, 0); SHORT("MIPS", mips, 2); SHORT("MFLOPS", mflops, 2); if (!fpu) { box(X + 64, y, 80, 8, 0); right(632, y, "FAILED", HOT); } SHORT("3D score", mark3d, 0); SHORT("Rays/s", raysps, 0); SHORT("Paths/s", pathsps, 0);
    txt(X, 214, "CLICK: MORE PAGES", INK); txt(X, 226, "ESC: MENU", INK); pagelist(8);
}
