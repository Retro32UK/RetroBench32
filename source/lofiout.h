/* SPDX-License-Identifier: GPL-3.0-or-later   one tick or less: to 8 bits, warm, and with the error carried on to the next one */
static s32 lwarm[2], lerr[2];
static int lleft;                  /* what is left of this 1/50 s */
static void lofirun(s8 *left, s8 *right, int n, int fine) {
    while (n > 0) { int k = n < LCHUNK ? n : LCHUNK, i, c; if (!lleft) { lofitick(); lleft = 441; } if (k > lleft) k = lleft; lofimix(k, fine);
        for (c = 0; c < 2; c++) { s8 *o = c ? right : left; s32 w = lwarm[c], e = lerr[c], *q = lmix[c]; for (i = 0; i < k; i++) { s32 x = *q++ >> 6; w += (x - w) * 5 >> 3; x = w + e; { s32 y = x + 128 >> 8; if (y > 127) y = 127; else if (y < -127) y = -127; else e = x - (y << 8); *o++ = y; } } lwarm[c] = w; lerr[c] = e; }
        left += k; right += k; n -= k; lleft -= k; }
}
