/* SPDX-License-Identifier: GPL-3.0-or-later
   The music of the particle demo: 75 beats a minute, swung, 32 bars. A fast processor mixes nine voices into two; else the four voices of the
   sound chip play it. Included by demo.c; lofitest.c turns it into a WAV file on any computer. */
#include "b/lofi.h"
struct voice { const s8 *p; u32 pos, step, len, loop; s16 vol, pan, fall; u8 hold; };        /* vol 0 to 256 * 64, pan -64 left to 64 right, fall: how much of it goes 50 times a second, in 1/1024 */
enum { V_KICK, V_SNARE, V_HAT, V_BASS, V_KEYS, V_KEYS2, V_LEAD, V_ECHO, V_DUST, VOICES };
static struct voice lv[VOICES]; static const s8 *lofidata; static int lstep, lwait, lduck, lsnare, lkeys, lphase; static u8 lhit[VOICES], lwhat[VOICES];
/* 2 ^ (n / 12) * 65536 for one octave */
static const u32 SEMI[12] = { 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715 };
static u32 pitch(int n) { int o = 0; while (n < 0) n += 12, o--; while (n >= 12) n -= 12, o++; return o < 0 ? SEMI[n] >> -o : SEMI[n] << o; }
/* what is played and when, for the particles that dance to it. The time is in samples */
struct beat { u32 at; u8 voice, key, vol; }; static struct beat lbeat[64]; static volatile u32 lbeats; static u32 lticks; static int lpeek;
#define AHEAD 7         /* known this many 1/50 s before it is heard: a slow Amiga needs that long to draw */
static void beat(int v, int key, int vol) { struct beat *b = &lbeat[lbeats & 63]; b->at = (lticks + AHEAD) * 441; b->voice = v; b->key = key; b->vol = vol > 255 ? 255 : vol; lbeats++; }
static u32 lrate[LOFIRATES];          /* 16384 * rate of the instrument / that of the mixer */
static void hit(int v, int inst, int note, int vol, int pan, int fall, int hold) {
    struct voice *c = &lv[v]; u32 r = lrate[inst]; if (lpeek) { beat(v, note, vol); return; } if (INST[inst].note && note) { u32 s = pitch(note - INST[inst].note); r = r * (s >> 4) >> 12; }
    c->p = lofidata + INST[inst].at; c->pos = 0; c->step = r; c->len = (u32)INST[inst].len << 14; c->loop = (u32)INST[inst].loop << 14; c->vol = vol * 64; c->pan = pan; c->fall = fall; c->hold = hold; lhit[v] = 1; lwhat[v] = inst;
}
/* the chords, four bars each: F E D C; again; A D F E; the last with a way home */
static const u8 ROOT[16] = { 53, 52, 50, 48, 53, 52, 50, 48, 45, 50, 53, 52, 45, 50, 53, 48 }, MAJOR[16] = { 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 1 }, LOW[16] = { 29, 28, 38, 36, 29, 28, 38, 36, 33, 38, 29, 28, 33, 38, 29, 36 };
struct note { u8 at, key, vol; };       /* at: bar * 16 + step, in phrases of four bars */
static const struct note P1[] = { { 2, 76, 200 }, { 4, 79, 220 }, { 7, 81, 240 }, { 16, 79, 220 }, { 22, 76, 190 }, { 34, 74, 200 }, { 36, 77, 220 }, { 39, 76, 210 }, { 48, 74, 200 }, { 51, 72, 220 }, { 56, 67, 190 }, { 255 } },
    P2[] = { { 0, 72, 200 }, { 3, 76, 210 }, { 6, 74, 190 }, { 16, 71, 190 }, { 20, 74, 210 }, { 26, 76, 220 }, { 32, 77, 230 }, { 35, 76, 210 }, { 38, 72, 190 }, { 48, 74, 210 }, { 56, 76, 200 }, { 59, 79, 230 }, { 255 } },
    P3[] = { { 2, 76, 220 }, { 6, 72, 200 }, { 8, 74, 200 }, { 18, 77, 220 }, { 22, 74, 200 }, { 24, 69, 190 }, { 34, 72, 200 }, { 38, 76, 210 }, { 42, 79, 230 }, { 48, 79, 210 }, { 52, 74, 200 }, { 56, 71, 190 }, { 255 } },
    P4[] = { { 4, 81, 210 }, { 7, 79, 200 }, { 10, 76, 200 }, { 20, 74, 200 }, { 23, 72, 190 }, { 26, 69, 190 }, { 36, 72, 200 }, { 39, 74, 200 }, { 42, 76, 220 }, { 50, 67, 200 }, { 54, 72, 210 }, { 255 } };
static const struct note *const TUNE[8] = { 0, P1, P2, 0, P1, P3, P4, P2 };       /* 0: only the chords */
static void lofistep(void) {
    int bar = lstep >> 4 & 31, s = lstep & 15, h = bar & 15, q = bar >> 2, last = (bar & 3) == 3, full = bar >= 2 && !(bar >= 12 && bar < 14); const struct note *n;
    /* keys: on the one, and once more behind the beat */
    if (s == 0 || s == (bar & 1 ? 10 : 7)) { int again = s != 0; lkeys ^= 1; if (!lpeek) lv[V_KEYS + !lkeys].fall = 330; hit(V_KEYS + lkeys, MAJOR[h] ? L_MAJ : L_MIN, ROOT[h], again ? 105 : 150, 0, 4, 0); }
    /* bass */
    if (s == 0) hit(V_BASS, L_BASS, LOW[h], 256, 0, 9, full ? 58 : 90);
    if (bar >= 1) { if (bar & 1) { if (s == 10) hit(V_BASS, L_BASS, LOW[h] + (LOW[h] < 32 ? 12 : 0), 215, 0, 14, 24); if (s == 13) hit(V_BASS, L_BASS, LOW[h] + 7, 200, 0, 14, 20); }
        else { if (s == 7) hit(V_BASS, L_BASS, LOW[h], 210, 0, 16, 18); if (s == 10) hit(V_BASS, L_BASS, LOW[h] + 7, 225, 0, 12, 30); if (s == 14) hit(V_BASS, L_BASS, LOW[h + 1 & 15] + (LOW[h + 1 & 15] > 30 ? -1 : 1), 190, 0, 16, 16); } }
    /* drums: the snare comes a little late */
    if (full) {
        if (s == 0 || s == 10 || (s == 7 && bar & 1) || (s == 3 && last)) { hit(V_KICK, L_KICK, 0, s == 0 || s == 10 ? 256 : 190, 0, 0, 0); lduck = 150; }
        if (s == 4 || s == 12) lsnare = 175; if (s == 15 && last) lsnare = 70; if (s == 9 && (bar & 1)) lsnare = 40;
        if (!(s & 1)) hit(V_HAT, L_HAT, 0, s & 2 ? 105 : 70, 22, 0, 0); else if (s == 3 || s == 11 || (s == 13 && last)) hit(V_HAT, L_HAT, 0, 45, 22, 0, 0);
    } else if (s == 4 || s == 12) hit(V_HAT, L_HAT, 0, 70, 22, 0, 0);
    if ((n = TUNE[q])) for (; n->at != 255; n++) { int at = lstep & 63; if (n->at == at) hit(V_LEAD, L_LEAD, n->key, n->vol * 78 >> 8, -14, 6, 0); if (n->at + 3 == at) hit(V_ECHO, L_LEAD, n->key, n->vol * 30 >> 8, 44, 8, 0); }
    lstep++;
}
static void lofipeek(void) { int k = lkeys, d = lduck, q = lsnare; lpeek = 1; lsnare = 0; lofistep(); if (lsnare) beat(V_SNARE, 0, lsnare); lpeek = 0; lstep--; lkeys = k; lduck = d; lsnare = q; }
/* 50 times a second */
static void lofitick(void) {
    int i; for (i = 0; i < VOICES; i++) { struct voice *c = &lv[i]; if (!c->p) continue; if (c->hold && !--c->hold) c->fall = 200; if (c->fall) c->vol -= (s32)c->vol * c->fall >> 10; if (c->vol > 0) { if (c->fall) c->vol--; } else c->vol = 0; }
    lduck -= lduck >> 3; lphase++; lticks++; if (lsnare) { hit(V_SNARE, L_SNARE, 0, lsnare, -6, 0, 0); lsnare = 0; }
    if (--lwait <= 0) { lwait = lstep & 1 ? 8 : 12; lofistep(); } else if (lwait == AHEAD) lofipeek();
}
static void lofistart(const s8 *data, u32 rate) { int i; lofidata = data; for (i = 0; i < VOICES; i++) lv[i].p = 0, lv[i].vol = 0, lhit[i] = 0; for (i = 0; i < LOFIRATES; i++) lrate[i] = (INST[i].rate * 16384 + rate / 2) / rate; lbeats = lticks = 0; lstep = lwait = lduck = lsnare = lphase = 0; hit(V_DUST, L_DUST, 0, 34, 0, 0, 0); }
/* slow waves for the keys: they wander from side to side. -64 to 64 */
static int sway(void) { int a = lphase * 9 & 511; a = a < 256 ? a - 128 : 383 - a; return a * (192 - (a < 0 ? -a : a)) >> 8; }
/* the mixer: n of 16 bits, left and right. fine: in between the samples */
#define LCHUNK 128
static const u8 GAIN[VOICES] = { 37, 46, 84, 30, 86, 86, 56, 56, 56 };      /* how loud in this mix: 64 is as it comes */
static s32 lmix[2][LCHUNK];
static void lofimix(int n, int fine) {
    int i, k, sw = sway(); for (k = 0; k < n; k++) lmix[0][k] = lmix[1][k] = 0;
    for (i = 0; i < VOICES; i++) { struct voice *c = &lv[i]; const s8 *p = c->p; s32 vol = (c->vol >> 6) * GAIN[i] >> 6, *L = lmix[0], *Q = lmix[1]; u32 pos = c->pos, step = c->step, len = c->len; int pan = c->pan; s16 l, r; if (!p || vol <= 0) continue;
        if (i == V_KEYS || i == V_KEYS2) pan = sw; if (i == V_KEYS || i == V_KEYS2 || i == V_DUST) vol = vol * (256 - lduck) >> 8; if (i == V_BASS) vol = vol * (400 - lduck) / 400; l = vol * (64 - (pan > 0 ? pan : 0)) >> 6; r = vol * (64 + (pan < 0 ? pan : 0)) >> 6;
        for (k = 0; k < n; k++) {
            const s8 *a = p + (pos >> 14); s16 v = *a; if (fine) v = (v << 6) + ((s16)(a[1] - v) * (s16)(pos & 16383) >> 8); else v <<= 6;       /* 16 by 16 bits: quick on every 68000 */
            *L++ += v * l; if (l == r) *Q++ += v * l; else *Q++ += v * r;
            pos += step; if (pos >= len) { if (c->loop) pos -= c->loop; else { c->p = 0; break; } }
        }
        c->pos = pos; }
}
