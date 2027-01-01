#!/usr/bin/env python3
"""The names of the expansion boards, from the database of identify.library (Richard Koerber, LGPL 3), for page.c: b/boards.h"""
import re
F = {(2017, 11): 'Series II / G-Force', (8512, 11): 'Blizzard 1230-II / CyberStorm 060', (8512, 12): 'Blizzard 1220 / CyberStorm', (8512, 17): 'Blizzard 1230-IV / 1260', (8512, 24): 'Blizzard 2060', (8512, 100): 'CyberStorm MK-III / PPC', (8738, 35): 'Apollo accelerator', (4626, 42): 'Catweasel'}
KIND = {'RAM': 'memory', 'TURBO': 'accelerator', 'TURBOANDRAM': 'accelerator', 'TURBOSCSIHD': 'accelerator', 'SCSIHD': 'SCSI', 'HD': 'hard disk', 'IDEHD': 'IDE', 'GFX': 'graphics', 'ETHERNET': 'network', 'AUDIO': 'sound', 'SOUND': 'sound', 'MULTIIO': 'I/O', 'VIDEO': 'video', 'BRIDGE': 'PC bridge'}
out = b''; n = m = 0; cur = None
def clean(s):
    s = re.sub(r'\\x([0-9A-Fa-f]{2})', lambda k: chr(int(k.group(1), 16)), s); s = s.replace("\\'", "'").replace('\\247', '')
    for a, b in ('äa', 'öo', 'üu', 'Äa', 'Öo', 'Üu', 'ßs', 'ée', '©c', '®r', '²2', '³3'): s = s.replace(a, b)
    return ''.join(c for c in s if 32 <= ord(c) < 127)
def flush():
    global out, m
    if cur and cur[2]: out += cur[0].to_bytes(2, 'big') + bytes([len(cur[2])]) + clean(cur[1])[:26].encode() + b'\0' + b''.join(bytes([p]) + t.encode() + b'\0' for p, t in cur[2]); m += 1
for l in open('ext/ID_Database.s', encoding='latin1'):
    l = re.sub(r'\\24[0]', "", l) if False else l
    if k := re.match(r'\s+manuf\s+(\d+),"(.*?)"', l): cur = [int(k[1]), k[2], []]
    elif re.match(r'\s+endmf\s', l): flush(); cur = None
    elif cur and (k := re.match(r'\s+board(a?)\s+(\d+),"(.*?)"(?:,"(.*?)")?,\s*(\w+)', l)):
        t = (k[3] + ' ' + k[4]) if k[1] else k[3]
        if t != '?': cur[2].append((int(k[2]), clean(t)[:33])); n += 1
    elif cur and (k := re.match(r'\s+boardf\s+(\d+),(\w+)', l)):
        i = int(k[1]); cur[2].append((i, F.get((cur[0], i), k[2].split('_')[1].capitalize() + ' board'))); n += 1
cur = [25197, 'BigMig', [(1, 'hard disk'), (2, 'maths libraries'), (3, 'memory')]]; flush()      # MiSTer's BigMig, out of its source: not in the database
out += b'\0\0\0'
open('b/boards.h', 'w').write('static const u8 BOARDS[] = {%s};\n' % ','.join(map(str, out))); print('boards: %d of %d makers, %d bytes' % (n, m, len(out)))
