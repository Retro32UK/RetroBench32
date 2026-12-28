/* SPDX-License-Identifier: GPL-2.0-or-later
   Added to libmad's synth.c by build.py: one channel at a quarter of the rate, out of the lowest 8 of the 32 subbands. Of the 32 values of the transform
   only every fourth is needed then, and those are a transform of 8. As synth_half() otherwise. */
#define ROUND12(x) (((x) + (1L << 11)) >> 12)     /* as in dct32() */
static void dct4(mad_fixed_t a, mad_fixed_t b, mad_fixed_t c, mad_fixed_t d, mad_fixed_t *o) {
  mad_fixed_t s = a + d, t = b + c, u = a - d, v = b - c;
  o[0] = s + t; o[2] = mad_f_mul(s - t, MAD_F(0x0b504f33)); o[1] = mad_f_mul(u, MAD_F(0x0ec835e8)) + mad_f_mul(v, MAD_F(0x061f78aa)); o[3] = mad_f_mul(u, MAD_F(0x061f78aa)) - mad_f_mul(v, MAD_F(0x0ec835e8));
}
#define EIGHT(op, f, p) op(hi, lo, (f)[0], (p)[0]); MLA(hi, lo, (f)[1], (p)[14]); MLA(hi, lo, (f)[2], (p)[12]); MLA(hi, lo, (f)[3], (p)[10]); MLA(hi, lo, (f)[4], (p)[8]); MLA(hi, lo, (f)[5], (p)[6]); MLA(hi, lo, (f)[6], (p)[4]); MLA(hi, lo, (f)[7], (p)[2])
#define EIGHTB(op, f, p) op(hi, lo, (f)[0], (p)[31 - 16]); MLA(hi, lo, (f)[1], (p)[31 - 14]); MLA(hi, lo, (f)[2], (p)[31 - 12]); MLA(hi, lo, (f)[3], (p)[31 - 10]); MLA(hi, lo, (f)[4], (p)[31 - 8]); MLA(hi, lo, (f)[5], (p)[31 - 6]); MLA(hi, lo, (f)[6], (p)[31 - 4]); MLA(hi, lo, (f)[7], (p)[31 - 2])
void mad_synth_quarter(struct mad_synth *synth, struct mad_frame const *frame) {
  unsigned int phase = synth->phase, s, sb, pe, po, slot, ns = MAD_NSBSAMPLES(&frame->header); mad_fixed_t *pcm = synth->pcm.samples[0], (*filter)[2][2][16][8] = &synth->filter[0];
  register mad_fixed64hi_t hi; register mad_fixed64lo_t lo; mad_fixed_t const *ptr; synth->pcm.length = 8 * ns; synth->pcm.channels = 1;
  for (s = 0; s < ns; ++s, pcm += 8) {
    mad_fixed_t const *in = frame->sbsample[0][s]; mad_fixed_t e[4], o[4], (*l)[8] = (*filter)[0][phase & 1], (*h)[8] = (*filter)[1][phase & 1], (*fe)[8] = l, (*fx)[8] = (*filter)[0][~phase & 1], (*fo)[8] = (*filter)[1][~phase & 1];
    slot = phase >> 1; dct4(in[0] + in[7], in[1] + in[6], in[2] + in[5], in[3] + in[4], e);
    dct4(mad_f_mul(in[0] - in[7], MAD_F(0x1f6297cf)), mad_f_mul(in[1] - in[6], MAD_F(0x1a9b6629)), mad_f_mul(in[2] - in[5], MAD_F(0x11c73b3a)), mad_f_mul(in[3] - in[4], MAD_F(0x063e2e10)), o);
    o[0] >>= 1; o[1] -= o[0]; o[2] -= o[1]; o[3] -= o[2];
    h[15][slot] = ROUND12(e[0]); h[11][slot] = ROUND12(o[0]); h[7][slot] = ROUND12(e[1]); h[3][slot] = ROUND12(o[1]); l[0][slot] = ROUND12(e[2]); l[4][slot] = ROUND12(o[2]); l[8][slot] = ROUND12(e[3]); l[12][slot] = ROUND12(o[3]);
    pe = phase & ~1; po = ((phase - 1) & 0xf) | 1;
    ptr = D[0] + po; EIGHT(ML0, fx[0], ptr); MLN(hi, lo); ptr = D[0] + pe; EIGHT(MLA, fe[0], ptr); pcm[0] = SHIFT(MLZ(hi, lo));
    for (sb = 4; sb < 16; sb += 4) {
      ptr = D[sb] + po; EIGHT(ML0, fo[sb - 1], ptr); MLN(hi, lo); ptr = D[sb] + pe; EIGHT(MLA, fe[sb], ptr); pcm[sb >> 2] = SHIFT(MLZ(hi, lo));
      ptr = D[sb] - po; EIGHTB(ML0, fo[sb - 1], ptr); ptr = D[sb] - pe; EIGHTB(MLA, fe[sb], ptr); pcm[8 - (sb >> 2)] = SHIFT(MLZ(hi, lo)); }
    ptr = D[16] + po; EIGHT(ML0, fo[15], ptr); pcm[4] = SHIFT(-MLZ(hi, lo)); phase = (phase + 1) & 15; }
  synth->phase = phase;
}
