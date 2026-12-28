/* SPDX-License-Identifier: GPL-3.0-or-later     gcc -O2 lofitest.c -o b/lofitest && b/lofitest SECONDS > b/lofi.raw   (22050 Hz, 16 bits, stereo) */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef int16_t s16; typedef uint32_t u32; typedef int32_t s32;
#define LOFIRATES 8
#include "lofi.c"
#include "lofiout.h"
int main(int c, char **v) { static s8 d[70000], l[512], r[512]; FILE *f = fopen("b/lofi.bin", "rb"); int t, i, n = atoi(v[1]) * 50; fseek(f, 4, 0); if (!fread(d, 1, sizeof d, f)) return 1; lofistart(d, 22050);
    for (t = 0; t < n; t++) { lofirun(l, r, 441, 1); for (i = 0; i < 441; i++) { s16 o[2] = { l[i] * 256, r[i] * 256 }; fwrite(o, 4, 1, stdout); } } return 0; }
