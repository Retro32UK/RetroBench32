/* SPDX-License-Identifier: GPL-3.0-or-later */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned long u32; typedef signed char s8; typedef short s16; typedef long s32;
#define PMAX 6000
struct ball { s16 c[3], inv; u32 rr; u16 shiny; };
struct rays { struct ball ball[4]; s16 eye[3], sun[3]; u16 balls, turn; const u8 *lut, *gamma; const s16 (*sphere)[3]; };
struct part { s16 x, y, z, tx, ty, tz; };
/* everything that is compiled twice, for the 68000 and for the 68020 and later */
struct cpu {
    void (*c2p)(const u8 *src, u8 *dst, u32 plane, int depth, u32 pixels);
    void (*roto)(u8 *dst, const u8 *tex, s32 u, s32 v, s32 du, s32 dv, int w, int h);
    u32 (*unpack)(const u8 *src, u8 *dst);
    void (*mix)(s8 *dst, int n, const s8 *wave, u32 *pos, const u32 *step, const s16 *vol, int voices);
    int (*mp3)(const u8 *data, u32 size, int first, s8 *left, s8 *right, u32 *samples);      /* one frame; 0: from the beginning again */
    void (*glow)(u8 *pic, u32 size, int up, int side);
    void (*splat)(struct part *p, u32 n, u8 *pic, const s16 *rec, const s16 *turn, int morph, int zoom, int cx, int cy, int light, int gain);
    void (*warp)(struct part *p, u32 n, u8 *pic, const s16 *recip, int speed, int gain);
    void (*fall)(struct part *p, u32 n, int steps);
    void (*chaos)(u32 n, u8 *pic, const s16 *sin, const s16 *k, int light);
    void (*tunnel)(u8 *dst, const u16 *lut, const u8 *tex, int at);
    void (*fire)(u8 *pic);
    void (*tri)(u8 *pic, const s16 *a, const s16 *b, const s16 *c, const u8 *tex, int kind);       /* x, y, and shade or u and v; 0 flat, 1 Gouraud, 2 texture */
    void (*land)(u8 *pic, const u8 *map, int px, int py, int look, const short *sine);
    void (*poly)(u8 *pic, const s16 *p, int n, int col, int sub, const u8 *tex);        /* convex, clockwise; x, y, u, v; sub: how much darker, 128: nought is a hole */
    u32 (*rayline)(u8 *pic, const struct rays *R, int y, int step, int first);
    u32 (*pathline)(u8 *pic, u16 *sum, const struct rays *R, int y, int n, int step);        /* step: 4, 2 or 1; + 8: the even ones are there already */
    void (*c2pdark)(const u8 *src, u8 *dst, u32 plane, u32 pixels, u8 *had);
    int (*mp3mono)(const u8 *data, u32 size, int first, s8 *out, s8 *none, u32 *samples);      /* the same in mono at 11025 Hz */
};
extern const struct cpu cpu_00, cpu_20;
extern void dhry(u32 rounds); extern void adds(u32 n); extern void chipmode(u32 mode); extern void fpu_ops(u32 n);
extern void fpu_mandel(u8 *dst, int w, int h, s32 zoom);
void *memcpy(void *, const void *, __SIZE_TYPE__); void *memset(void *, int, __SIZE_TYPE__); void *memmove(void *, const void *, __SIZE_TYPE__);
extern void particles256(struct part *p, s32 n, u8 *plane, const s16 *rec, const s16 *sines, s32 morph);
extern void particles(struct part *p, s32 n, u8 *plane, const s16 *rec, const s16 *sines, s32 morph);
