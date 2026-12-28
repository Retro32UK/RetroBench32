# SPDX-License-Identifier: GPL-3.0-or-later
"""What build.py changes in libmad for the test at 11 kHz mono: with mad_mono set, layer3.c works out one channel and its lowest 8 subbands only"""
def layer3(s):
    def r(a, b):
        nonlocal s; assert s.count(a) == 1, (a[:60], s.count(a)); s = s.replace(a, b)
    r('/*\n * NAME:\tIII_decode()', 'int mad_mono;\n\n/*\n * NAME:\tIII_decode()')
    r('      unsigned int part2_length;\n\n      sfbwidth[ch]', '''      unsigned int part2_length;

      if (ch && mad_mono && middle) { mad_bit_skip(ptr, channel->part2_3_length); continue; }      /* the middle is all there is to hear */
      sfbwidth[ch]''')
    r('    enum mad_error error;\n\n    for (ch = 0; ch < nch; ++ch) {\n      struct channel *channel', '    enum mad_error error;\n    int middle = header->mode == MAD_MODE_JOINT_STEREO && header->mode_extension == 2;\n\n    for (ch = 0; ch < nch; ++ch) {\n      struct channel *channel')
    r('    if (header->mode == MAD_MODE_JOINT_STEREO && header->mode_extension) {', '''    if (mad_mono) {
      struct channel *a = &granule->ch[0], *b = &granule->ch[1]; int n = a->block_type == 2 ? 576 : 162;
      if (middle) { for (ch = 0; ch < n; ch++) if (xr[0][ch]) xr[0][ch] = mad_f_mul(xr[0][ch], MAD_F(0x0b504f33)); }
      else if (nch == 2 && a->block_type == b->block_type && !((a->flags ^ b->flags) & mixed_block_flag)) for (ch = 0; ch < n; ch++) xr[0][ch] = (xr[0][ch] + xr[1][ch]) >> 1;
      nch = 1;
    }
    else if (header->mode == MAD_MODE_JOINT_STEREO && header->mode_extension) {''')
    r('\tIII_aliasreduce(xr[ch], 576);\n\n      l = 0;', '\tIII_aliasreduce(xr[ch], mad_mono ? 162 : 576);\n\n      l = 0;')
    r('      i = 576;\n      while', '      i = mad_mono ? 144 : 576;\n      while')
    r('for (sb = sblimit; sb < 32; ++sb)', 'for (sb = sblimit; sb < (mad_mono ? 8 : 32); ++sb)')
    # the number of channels is that of the frame again for the second half
    r('  for (gr = 0; gr < ngr; ++gr) {\n    struct granule *granule = &si->gr[gr];\n    unsigned char const *sfbwidth[2];', '  for (gr = 0; gr < ngr; ++gr) {\n    struct granule *granule = &si->gr[gr];\n    unsigned int const channels = nch;\n    unsigned char const *sfbwidth[2];')
    r('\tif (sb & 1)\n\t  III_freqinver(sample, sb);\n      }\n    }\n  }\n\n  return MAD_ERROR_NONE;', '\tif (sb & 1)\n\t  III_freqinver(sample, sb);\n      }\n    }\n    nch = channels;\n  }\n\n  return MAD_ERROR_NONE;')
    return s
def synth(s): return s + '\n#include "quarter.h"\n'
