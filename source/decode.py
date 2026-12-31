#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Reads the QR code of RetroBench32: python3 decode.py photo.jpg ..., or the text a telephone shows instead of a file.
Photos need: pip install zxing-cpp pillow"""
import re, sys
NAMES = dict(re.findall(r'"([^"]+)", "([A-Z]{2})"', open(__file__.replace('decode.py', 'qr.c')).read().split('QRKEY[]')[1].split('};')[0]))
NAMES = {code: name for name, code in reversed(list(NAMES.items()))}

def show(text):
    body = text.strip().rsplit('/R/', 1)[-1]; h = 0; front, _, rest = body.partition('*'); known, _, check = body.rpartition('ZZ')
    for c in known.encode(): h = (h * 31 + c) % 65521
    print('RetroBench32', front.replace('+', '  '), '' if check == str(h) else '   THE CHECK NUMBER IS WRONG')
    fps = 60 if 'NTSC' in front.split('+') else 50
    for code, figure in re.findall(r'([A-Z]{2})([0-9.]+)', rest):
        if code == 'ZZ': continue
        name = f'Particles at {fps} fps' if code == 'PF' else NAMES.get(code, code)
        print(f'  {name:24}{figure:>12}')

for a in sys.argv[1:]:
    if '*' in a: show(a); continue
    import zxingcpp; from PIL import Image, ImageOps
    found = zxingcpp.read_barcodes(ImageOps.exif_transpose(Image.open(a)).convert('RGB')); print(a)
    for f in found: show(f.text)
    if not found: print('  no code found')
