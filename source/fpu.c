/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "bench.h"
void fpu_mandel(u8 *dst, int w, int h, s32 zoom) {
    int x, y, i; float s = 3.2f / (float)w; float k = 1.0f; while (zoom-- > 0) k *= 0.93f; s *= k;
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
        float a = (float)(x - w / 2) * s - .7436f, b = (float)(y - h / 2) * s + .1318f, p = 0, q = 0, pp, qq;
        for (i = 0; i < 48; i++) { pp = p * p; qq = q * q; if (pp + qq > 4.0f) break; q = (p + p) * q + b; p = pp - qq + a; }
        *dst++ = i == 48 ? 0 : i * 5 + 8;
    }
}
/* 20 additions and multiplications of registers a round. fmove.l: after fmove.s the assembler takes #1 for the bits of a number that a 68040 cannot load by itself */
void fpu_ops(u32 n) {
    __asm__ volatile("fmove.l #0,%%fpcr\n\tfmove.l #1,%%fp0\n\tfmove.l #1,%%fp1\n\tfmove.l #1,%%fp2\n\tfmove.l #1,%%fp3\n\tfmove.l #1,%%fp4\n\tfmove.l #0,%%fp5\n1:\t.rept 5\n\tfadd.x %%fp5,%%fp1\n\tfmul.x %%fp0,%%fp2\n\tfadd.x %%fp5,%%fp3\n\tfmul.x %%fp0,%%fp4\n\t.endr\n\tsubq.l #1,%0\n\tbne 1b" : "+d"(n) : : "fp0", "fp1", "fp2", "fp3", "fp4", "fp5", "cc");
}
