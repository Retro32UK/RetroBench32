/* SPDX-License-Identifier: GPL-3.0-or-later. The little that libmad wants; compiled for each processor */
typedef __SIZE_TYPE__ size_t; typedef unsigned long u32;
void *memcpy(void *d, const void *s, size_t n) {
    char *a = d; const char *b = s;
    if (!(((size_t)a | (size_t)b) & 1)) { long *x = (long *)a; const long *y = (const long *)b; for (; n >= 16; n -= 16) { *x++ = *y++; *x++ = *y++; *x++ = *y++; *x++ = *y++; } a = (char *)x; b = (const char *)y; }
    while (n--) *a++ = *b++; return d;
}
void *memmove(void *d, const void *s, size_t n) { char *a = d; const char *b = s; if (a <= b) return memcpy(d, s, n); while (n--) a[n] = b[n]; return d; }
void *memset(void *d, int c, size_t n) { char *a = d; while (n--) *a++ = c; return d; }
int memcmp(const void *a, const void *b, size_t n) { const unsigned char *x = a, *y = b; for (; n--; x++, y++) if (*x != *y) return *x - *y; return 0; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *(const unsigned char *)a - *(const unsigned char *)b; }
void abort(void) { for (;;) *(volatile unsigned short *)0xdff180 = 0xf00; }
#ifndef LOADER
static char pool[2][1160 * 4] __attribute__((aligned(4))); static int turn;          /* libmad asks for two blocks and never gives them back in earnest */
void *malloc(size_t n) { return n <= sizeof pool[0] ? memset(pool[turn++ & 1], 0, n) : 0; }
void *calloc(size_t a, size_t b) { return malloc(a * b); }
void free(void *p) { (void)p; }
#endif
#ifndef __mc68020__
#define MULU(a, b) ({ u32 r_ = (a); __asm__("mulu.w %1,%0" : "+d"(r_) : "d"((unsigned short)(b))); r_; })     /* written with a *, gcc may call this function again */
u32 __mulsi3(u32 a, u32 b) { u32 r = MULU(a, b); if ((a | b) >> 16) r += (MULU(a >> 16, b) + MULU(b >> 16, a)) << 16; return r; }
u32 __udivsi3(u32 a, u32 b) {
    if (b < 0x10000) { unsigned short d = b, hi = a >> 16; u32 q = hi / d, r = hi % d; r = r << 16 | (a & 0xffff); __asm__("divu.w %1,%0" : "+d"(r) : "d"(d)); return q << 16 | (r & 0xffff); }
    { u32 q = 0, r = 0; int i; for (i = 31; i >= 0; i--) { r = r << 1 | (a >> i & 1); if (r >= b) { r -= b; q |= 1UL << i; } } return q; }
}
u32 __umodsi3(u32 a, u32 b) { u32 q = __udivsi3(a, b); __asm__("" : "+d"(q)); return a - __mulsi3(q, b); }     /* or gcc sees a modulo in it, and calls this again */
long __divsi3(long a, long b) { u32 q = __udivsi3(a < 0 ? -a : a, b < 0 ? -b : b); return (a ^ b) < 0 ? -(long)q : (long)q; }
long __modsi3(long a, long b) { long q = __divsi3(a, b); __asm__("" : "+d"(q)); return a - (long)__mulsi3(q, b); }
#endif
int sprintf(char *s, const char *f, ...) { (void)f; *s = 0; return 0; }     /* only named by a part of libmad that is never called */
