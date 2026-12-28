/* SPDX-License-Identifier: GPL-3.0-or-later
   The work for the processor. Compiled twice, see build.py: names of the second set start with m20_ */
#include "bench.h"
#include "ext/libmad/mad.h"
extern const short BSIN[];

#define M(a, b, s, m) t = ((b >> s) ^ a) & m; a ^= t; b ^= t << s;
static void c2p(const u8 *src, u8 *dst, u32 plane, int depth, u32 pixels) {
    const u32 *s = (const u32 *)src;
    for (; pixels; pixels -= 32, s += 8, dst += 4) {
        u32 a = s[0], b = s[1], c = s[2], d = s[3], e = s[4], f = s[5], g = s[6], h = s[7], t; u8 *q = dst;
        M(a, e, 16, 0xffff) M(b, f, 16, 0xffff) M(c, g, 16, 0xffff) M(d, h, 16, 0xffff)
        M(a, c, 8, 0xff00ff) M(b, d, 8, 0xff00ff) M(e, g, 8, 0xff00ff) M(f, h, 8, 0xff00ff)
        /* pixels 0 to 7 are now in a c e g b d f h */
        M(a, b, 4, 0x0f0f0f0f) M(c, d, 4, 0x0f0f0f0f) M(e, f, 4, 0x0f0f0f0f) M(g, h, 4, 0x0f0f0f0f)
        M(a, e, 2, 0x33333333) M(c, g, 2, 0x33333333) M(b, f, 2, 0x33333333) M(d, h, 2, 0x33333333)
        M(a, c, 1, 0x55555555) M(e, g, 1, 0x55555555) M(b, d, 1, 0x55555555) M(f, h, 1, 0x55555555)
        *(u32 *)q = h; q += plane; *(u32 *)q = f; q += plane; *(u32 *)q = d; q += plane; *(u32 *)q = b; q += plane; *(u32 *)q = g; q += plane;
        if (depth > 5) { *(u32 *)q = e; q += plane; *(u32 *)q = c; q += plane; *(u32 *)q = a; }
    }
}

static void roto(u8 *dst, const u8 *tex, s32 u, s32 v, s32 du, s32 dv, int w, int h) {
    int x, y;
    for (y = 0; y < h; y++, u -= dv, v += du) {
        u16 a = u >> 8, b = v >> 8, da = du >> 8, db = dv >> 8;                /* 8.8, the texture is 128 x 128 */
        for (x = w >> 2; x; x--) {
#define T *dst++ = tex[((b >> 1) & 0x3f80) | (a >> 8 & 127)]; a += da; b += db;
            T T T T
        }
    }
}

static u32 unpack(const u8 *s, u8 *out) {
    u8 *d = out; u32 n, o; int k, c;
    for (;;) {
        c = *s++; n = c >> 4; if (n == 15) do n += k = *s++; while (k == 255);
        while (n--) *d++ = *s++;
        o = *(const volatile u8 *)s++; o = o << 8 | *(const volatile u8 *)s++;      /* volatile, or gcc reads a word from an odd address */ if (!o) return d - out;
        n = c & 15; if (n == 15) do n += k = *s++; while (k == 255);
        for (n += 4; n; n--, d++) *d = d[-(s32)o];
    }
}

static void mix(s8 *dst, int n, const s8 *wave, u32 *pos, const u32 *step, const s16 *vol, int voices) {
    static s16 acc[512]; int i, v;
    for (i = 0; i < n; i++) acc[i] = 0;
    for (v = 0; v < voices; v++) {
        u32 p = pos[v], s = step[v]; s16 l = vol[v], *a = acc;
        for (i = n; i; i--) { *a++ += wave[p >> 16 & 1023] * l >> 6; p += s; }
        pos[v] = p;
    }
    for (i = 0; i < n; i++) { s16 a = acc[i]; dst[i] = a > 127 ? 127 : a < -128 ? -128 : a; }
}

static struct mad_stream stream; static struct mad_frame frame; static struct mad_synth synth;
static int mp3(const u8 *data, u32 size, int first, s8 *left, s8 *right, u32 *samples) {
    int i, n, c;
    if (first) { mad_stream_init(&stream); mad_frame_init(&frame); mad_synth_init(&synth); mad_stream_buffer(&stream, data, size); }
    *samples = 0;
    if (mad_frame_decode(&frame, &stream)) return MAD_RECOVERABLE(stream.error);
    mad_synth_frame(&synth, &frame); n = synth.pcm.length;
    for (c = 0; c < 2; c++) {               /* stereo in 8 bits at half the rate: what Paula can play */
        const mad_fixed_t *p = synth.pcm.samples[c]; s8 *o = c ? right : left;
        for (i = n >> 1; i; i--) { s32 a = (p[0] + p[1]) >> (MAD_F_FRACBITS + 1 - 7); p += 2; *o++ = a > 127 ? 127 : a < -128 ? -128 : a; }
    }
    *samples = n; return 1;
}

/* the least there is to an MP3: one channel at 11025 Hz (lowmp3.py, quarter.h) */
extern int mad_mono; extern void mad_synth_quarter(struct mad_synth *, struct mad_frame const *);
static int mp3mono(const u8 *data, u32 size, int first, s8 *out, s8 *none, u32 *samples) {
    int i, r; const mad_fixed_t *p; (void)none; *samples = 0; if (first) { mad_stream_init(&stream); mad_frame_init(&frame); mad_synth_init(&synth); mad_stream_buffer(&stream, data, size); }
    mad_mono = 1; r = mad_frame_decode(&frame, &stream); mad_mono = 0; if (r) return MAD_RECOVERABLE(stream.error); mad_synth_quarter(&synth, &frame); p = synth.pcm.samples[0];
    for (i = synth.pcm.length; i; i--) { s32 a = *p++ >> (MAD_F_FRACBITS - 7); *out++ = a > 127 ? 127 : a < -128 ? -128 : a; } *samples = synth.pcm.length * 4; return 1;
}

/* --- light: a picture of bytes, 320 x 256, that glows on */
static void c2pdark(const u8 *src, u8 *dst, u32 plane, u32 pixels, u8 *had) {        /* the same for pictures that are mostly black: what was black and still is costs no chip memory */
    const u32 *s = (const u32 *)src;
    for (; pixels; pixels -= 32, s += 8, dst += 4, had++) {
        if (s[0] | s[1] | s[2] | s[3] | s[4] | s[5] | s[6] | s[7]) { *had = 1; c2p((const u8 *)s, dst, plane, 8, 32); }
        else if (*had) { u8 *q = dst; int i; *had = 0; for (i = 8; i; i--, q += plane) *(u32 *)q = 0; }
    }
}
#define DARK(v) if (!((v) & 0xfcfcfcfc)) v = 0
static void glow(u8 *pic, u32 size, int up, int side) {
    u32 *p = (u32 *)pic, a, b; u32 n;
    if (up == 2) for (n = size >> 3; n; n--, p += 2) { a = p[0]; b = p[1]; if (!(a | b)) continue; a -= (a >> 2 & 0x3f3f3f3f) + (a >> 4 & 0x0f0f0f0f); b -= (b >> 2 & 0x3f3f3f3f) + (b >> 4 & 0x0f0f0f0f); DARK(a); DARK(b); p[0] = a; p[1] = b; }        /* gone soon: for what has to be sharp */
    else if (up) { for (n = (size - 320) >> 2; n; n--, p++) { a = *p; b = p[80]; if (!(a | b)) continue; a = (a >> 1 & 0x7f7f7f7f) + (b >> 1 & 0x7f7f7f7f); a -= a >> 4 & 0x0f0f0f0f; DARK(a); *p = a; } for (n = 80; n; n--) *p++ = 0; }        /* and drifts upwards */
    else {              /* or spreads: every time a quarter of the light goes to the neighbour on another side */
#define SPREAD(d) { a = p[0]; b = *(const u32 *)((const u8 *)p + (d)); if (a | b) { a = (a >> 1 & 0x7f7f7f7f) + (a >> 2 & 0x3f3f3f3f) + (b >> 2 & 0x3f3f3f3f) - (a >> 4 & 0x0f0f0f0f); DARK(a); *p = a; } }
        n = (size >> 2) - 160; p += 80;
        switch (side & 3) { case 0: for (; n; n--, p++) SPREAD(2) break; case 1: for (; n; n--, p++) SPREAD(320) break; case 2: for (p += n - 1; n; n--, p--) SPREAD(-2) break; default: for (p += n - 1; n; n--, p--) SPREAD(-320) }
    }
}
#define ADD(q, v) do { u32 _t = (q) + (v); if (_t > 255) _t = 255; (q) = _t; } while (0)
static void splat(struct part *p, u32 n, u8 *pic, const s16 *rec, const s16 *turn, int morph, int zoom, int cx, int cy, int light, int gain) {
    int far = morph & 2; s32 sa = turn[0], ca = turn[1], sb = turn[2], cb = turn[3];
    for (; n; n--, p++) {
        s32 x = p->x, y = p->y, z = p->z, X, Y, D, r; u32 v, h; u8 *q;
        if (morph & 1) { x += (p->tx - x) >> 4; y += (p->ty - y) >> 4; z += (p->tz - z) >> 4; p->x = x; p->y = y; p->z = z; }
        X = (x * ca - z * sa) >> 15; D = (x * sa + z * ca) >> 15; Y = (y * cb - D * sb) >> 15; D = (y * sb + D * cb) >> 15;
        r = rec[((D >> 6) + 256) & 511] * zoom >> 8; X = cx + (X * r >> 16); Y = cy + (Y * r >> 16);
        if ((u32)(X - 2) >= 316 || (u32)(Y - 2) >= 252) continue;
        q = pic + Y * 320 + X; if (D > 0 && far) continue; { s32 w = (light - (D >> 8)) * gain >> 8; v = w < 3 ? 3 : w; } h = v >> 1; ADD(q[0], v); ADD(q[1], h); ADD(q[-1], h); ADD(q[320], h); ADD(q[-320], h);
        if (D < -5000) { h >>= 1; ADD(q[321], h); ADD(q[319], h); ADD(q[-319], h); ADD(q[-321], h); }        /* the near ones are larger */
    }
}
static void warp(struct part *p, u32 n, u8 *pic, const s16 *recip, int speed, int gain) {        /* stars on their way past us */
    for (; n; n--, p++) {
        s32 z = p->tz - speed, r, X, Y; u32 v, h; u8 *q; if (z < 48) z += 3950; p->tz = z; r = recip[z >> 2];
        X = 160 + (p->tx * r >> 16); Y = 128 + (p->ty * r >> 16); if ((u32)(X - 2) >= 316 || (u32)(Y - 2) >= 252) continue;
        q = pic + Y * 320 + X; v = ((4100 - z) * gain >> 13) + 2; h = v >> 1; ADD(q[0], v); if (z < 2600) { ADD(q[1], h); ADD(q[-1], h); ADD(q[320], h); ADD(q[-320], h); } if (z < 900) { ADD(q[2], h); ADD(q[-2], h); ADD(q[321], h); ADD(q[-321], h); ADD(q[319], h); ADD(q[-319], h); }
    }
}
static void fall(struct part *p, u32 n, int steps) {
    for (; n; n--, p++) { p->x += p->tx * steps; p->y += p->ty * steps; p->z += p->tz * steps; p->tx -= p->tx * steps >> 6; p->tz -= p->tz * steps >> 6; p->ty += (4 * steps) - (p->ty * steps >> 6); if (p->y > 15000) p->y = 15000, p->ty = -p->ty >> 1; }
}
static void chaos(u32 n, u8 *pic, const s16 *sn, const s16 *k, int light) {       /* x' = sin ay + c cos ax, y' = sin bx + d cos by; 1 is 4096 */
    s32 a = k[0] * 26L, b = k[1] * 26L, c = k[2] * 41L, d = k[3] * 41L, x = 400, y = 400;
    for (; n; n--) {
        s32 X = (sn[(y * a >> 16) & 1023] >> 3) + (c * sn[((x * a >> 16) & 1023) + 256] >> 15), Y = (sn[(x * b >> 16) & 1023] >> 3) + (d * sn[((y * b >> 16) & 1023) + 256] >> 15); u8 *q; u32 px, py;
        x = X; y = Y; px = 160 + (x * 13 >> 10); py = 128 + (y * 11 >> 10); if (px >= 320 || py >= 256) continue; q = pic + py * 320 + px; ADD(*q, light);
    }
}
#undef T
/* a picture looked up in a table: the upper half of the way into a tunnel; the lower one is the same, half a turn on */
static void tunnel(u8 *d, const u16 *lut, const u8 *tex, int at) {
    const u16 *l = lut; int n; for (n = 32000 / 4; n; n--) {
#define T(x) *d++ = tex[(x + at) & 0x3fff];
        T(*l++) T(*l++) T(*l++) T(*l++) }
    for (n = 32000 / 4; n; n--) { T((*--l ^ 64)) T((*--l ^ 64)) T((*--l ^ 64)) T((*--l ^ 64)) }
#undef T
}
/* every point becomes the mean of four below it, a little darker */
static void fire(u8 *p) {
    int n;        /* (no table: what is static here shares its memory with the picture) */
    for (n = 320 * 200 / 4; n; n--) {
#define T { u32 a = p[319]; a += p[320]; a += p[321]; a += p[640]; *p++ = a > 5 ? (a - 4) >> 2 : 0; }
        T T T T }
#undef T
}
/* a triangle, seen from its front only */
static void tri(u8 *pic, const s16 *a, const s16 *b, const s16 *c, const u8 *tex, int kind) {
    s32 area = (s32)(s16)(b[0] - a[0]) * (s16)(c[1] - a[1]) - (s32)(s16)(c[0] - a[0]) * (s16)(b[1] - a[1]), xl, dl, xs, ds, ux, vx, uy, vy, u, v; const s16 *t; int y, end, half, longleft; u8 flat;
    if (area <= 0) return; flat = (a[2] + b[2] + c[2]) * 85 >> 8;
    if (a[1] > b[1]) t = a, a = b, b = t; if (b[1] > c[1]) t = b, b = c, c = t; if (a[1] > b[1]) t = a, a = b, b = t;
    if (a[1] < 0 || c[1] > 199 || a[0] < 0 || a[0] > 319 || b[0] < 0 || b[0] > 319 || c[0] < 0 || c[0] > 319 || a[1] == c[1]) return;
    area = (s32)(s16)(b[0] - a[0]) * (s16)(c[1] - a[1]) - (s32)(s16)(c[0] - a[0]) * (s16)(b[1] - a[1]); if (!area) return; longleft = area > 0;      /* the long side is on the left */
    if (kind) { s16 x1 = b[0] - a[0], y1 = b[1] - a[1], x2 = c[0] - a[0], y2 = c[1] - a[1], u1 = b[2] - a[2], u2 = c[2] - a[2]; ux = (((s32)u1 * y2 - (s32)u2 * y1) << 8) / area; uy = (((s32)u2 * x1 - (s32)u1 * x2) << 8) / area;
        if (kind == 2) { u1 = b[3] - a[3]; u2 = c[3] - a[3]; vx = (((s32)u1 * y2 - (s32)u2 * y1) << 8) / area; vy = (((s32)u2 * x1 - (s32)u1 * x2) << 8) / area; } }
    dl = ((s32)(c[0] - a[0]) << 16) / (c[1] - a[1]); xl = ((s32)a[0] << 16) + 0x8000; pic += a[1] * 320; y = a[1];
    for (half = 0; half < 2; half++) { const s16 *p = half ? b : a, *q = half ? c : b; end = q[1]; if (p[1] == q[1]) continue; ds = ((s32)(q[0] - p[0]) << 16) / (q[1] - p[1]); xs = ((s32)p[0] << 16) + 0x8000;
        for (; y < end; y++, xl += dl, xs += ds, pic += 320) { s16 l = (longleft ? xl : xs) >> 16, r = (longleft ? xs : xl) >> 16; u8 *d = pic + l; s16 n = r - l; if (n <= 0) continue;
            if (!kind) { u8 k = flat; do *d++ = k; while (--n); continue; }
            { s16 U, V, du = ux, dv; U = ((s32)a[2] << 7) + ((ux * (l - a[0]) + uy * (y - a[1])) >> 1); du = ux >> 1;
              if (kind == 1) { do { *d++ = (u16)U >> 7; U += du; } while (--n); continue; }
              V = ((s32)a[3] << 7) + ((vx * (l - a[0]) + vy * (y - a[1])) >> 1); dv = vx >> 1; do { *d++ = tex[(V & 0x3f80) | (U >> 7 & 127)]; U += du; V += dv; } while (--n); } } }
}
/* over a landscape, 128 x 128 heights, column by column (two pixels wide) from the front to the back */
static void land(u8 *pic, const u8 *map, int px, int py, int look, const short *sine) {
    s16 col, s; for (col = 0; col < 160; col++) { int a = (look + ((col - 80) * 3 >> 2)) & 1023; s16 dx = sine[a] >> 7, dy = sine[a + 256] >> 7; u16 x = px, y = py; s16 top = 200, z = 6; u8 *d = pic + 199 * 320 + col * 2, last = 0;
        for (s = 0; s < 56 && top > 0; s++) { s16 step = 1 + (s >> 3), h, sy, k; x += dx * step; y += dy * step; z += step; h = map[(y >> 1 & 0x3f80) | (x >> 8 & 127)];
            sy = 60 + (s16)((u16)((168 - h) * 88) / (u16)(z)); if (sy < 0) sy = 0; if (sy >= top) { last = h; continue; } k = h - 40 + ((s16)(h - last) * 6) - s; last = h; k = k < 8 ? 8 : k > 250 ? 250 : k; if (h == 62) k = 24 + (s >> 1);
            for (k = k << 8 | k; top > sy; top--, d -= 320) *(u16 *)d = k; }
        for (; top > 0; top--, d -= 320) { u16 k = 70 - (top >> 1); k = top > 120 ? 8 : k; *(u16 *)d = k << 8 | k; } }
}
static void poly(u8 *pic, const s16 *p, int n, int col, int sub, const u8 *tex) {
    int i, top = 0, li, ri, y, bot, le, re; s32 xl = 0, xr = 0, dl = 0, dr = 0, ul = 0, ur = 0, vl = 0, vr = 0, dul = 0, dur = 0, dvl = 0, dvr = 0; u32 c4 = col & 255; c4 |= c4 << 8; c4 |= c4 << 16;
    for (i = 1; i < n; i++) if (p[i * 4 + 1] < p[top * 4 + 1]) top = i; bot = p[top * 4 + 1]; for (i = 0; i < n; i++) if (p[i * 4 + 1] > bot) bot = p[i * 4 + 1];
    y = p[top * 4 + 1]; li = ri = top; le = re = y; pic += y * 320;
    for (; y < bot; y++, pic += 320) {
        if (y == le) { const s16 *a, *b; int h; do { a = p + li * 4; li = li ? li - 1 : n - 1; b = p + li * 4; } while (b[1] <= y); le = b[1]; h = b[1] - a[1]; xl = ((s32)a[0] << 16) + 0x8000; dl = ((s32)(b[0] - a[0]) << 16) / h; if (tex) ul = (s32)a[2] << 8, vl = (s32)a[3] << 8, dul = ((s32)(b[2] - a[2]) << 8) / h, dvl = ((s32)(b[3] - a[3]) << 8) / h; }
        if (y == re) { const s16 *a, *b; int h; do { a = p + ri * 4; ri = ri + 1 == n ? 0 : ri + 1; b = p + ri * 4; } while (b[1] <= y); re = b[1]; h = b[1] - a[1]; xr = ((s32)a[0] << 16) + 0x8000; dr = ((s32)(b[0] - a[0]) << 16) / h; if (tex) ur = (s32)a[2] << 8, vr = (s32)a[3] << 8, dur = ((s32)(b[2] - a[2]) << 8) / h, dvr = ((s32)(b[3] - a[3]) << 8) / h; }
        { s16 l = xl >> 16, w = (xr >> 16) - l; u8 *d = pic + l; if (w > 0) {
            if (!tex) { while ((u32)d & 3 && w > 0) *d++ = c4, w--; for (; w >= 16; w -= 16) { ((u32 *)d)[0] = c4; ((u32 *)d)[1] = c4; ((u32 *)d)[2] = c4; ((u32 *)d)[3] = c4; d += 16; } while (w-- > 0) *d++ = c4; }
            else { s16 u = ul >> 8, v = vl >> 8, du = 0, dv = 0; u8 s = sub & 127; if (w > 1) { du = (s16)((ur - ul) >> 8) / w; dv = (s16)((vr - vl) >> 8) / w; }
                if (sub & 128) do { u8 c = tex[(v & 0x7f00) >> 1 | (u >> 8 & 127)]; if (c) *d = c - s; d++; u += du; v += dv; } while (--w); else do { *d++ = tex[(v & 0x7f00) >> 1 | (u >> 8 & 127)] - s; u += du; v += dv; } while (--w); } } }
        xl += dl; xr += dr; ul += dul; ur += dur; vl += dvl; vr += dvr; }
}
#include "rays.c"
const struct cpu cpu_set = { c2p, roto, unpack, mix, mp3, glow, splat, warp, fall, chaos, tunnel, fire, tri, land, poly, rayline, pathline, c2pdark, mp3mono };
