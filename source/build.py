#!/usr/bin/env python3
"""Builds the disks: python3 build.py, needs gcc-m68k-linux-gnu, ffmpeg and numpy; ext/libmad and ext/font8x8_basic.h as in the README"""
import os, re, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import lowmp3
os.chdir(os.path.dirname(os.path.abspath(__file__))); P = 'm68k-linux-gnu-'
def sh(c):
    if subprocess.call(c, shell=True): sys.exit('failed: ' + c)
if not os.path.exists('b/logos.h'): sh('python3 logos.py')
if not os.path.exists('b/film.cdxl'): sh('python3 assets.py')
sh('python3 boards.py'); sh('python3 models.py')
if not os.path.exists('b/flame3d.h'): sh('python3 flame3d.py')
if not os.path.exists('ref.h'): open('ref.h', 'w').write('')
sh('python3 lofi.py')
DBG = sys.argv[1:] == ['debug']      # python3 build.py debug: the version that questions the machine (debug.c), instead of the usual ones
VER = '.'.join(re.search(r'#define %s +"([^"]*)"' % n, open('main.c').read()).group(1) for n in ('RELEASE', 'BUILD')[:1 + DBG])
import math; open('b/sin.h', 'w').write(','.join(str(round(32767 * math.sin(2 * math.pi * i / 1024))) for i in range(1280)))
MAD = 'stream frame layer3 layer12 synth bit huffman fixed timer'.split()
F = '-ffreestanding -fno-builtin -fomit-frame-pointer -O2 -w -I. -DFPM_DEFAULT -DHAVE_LIMITS_H -DNDEBUG -U_FORTIFY_SOURCE -fno-tree-loop-distribute-patterns -mstrict-align -fno-store-merging'
if DBG: F += ' -DDEBUGDISK'
sets = []; l3 = open('ext/libmad/layer3.c').read(); t = re.search(r'static\s+struct fixedfloat \{.*?\} const rq_table\[8207\] = \{\s*# include "rq_table.dat"\s*\};', l3, re.S).group(0)
kind = t[t.index('struct'):t.index('} const') + 1]; open('b/layer3.c', 'w').write(lowmp3.layer3(l3).replace(t, 'extern ' + kind + ' const rq_table[8207];'))       # 32 KB that both decoders share
open('b/synth.c', 'w').write(lowmp3.synth(open('ext/libmad/synth.c').read())); open('b/rq.c', 'w').write('#include "global.h"\n#include "fixed.h"\n#include "huffman.h"\n#include "layer3.h"\n' + kind + ' const rq_table[8207] = {\n#include "rq_table.dat"\n};\n')
sh('%sgcc -m68000 %s -Iext/libmad -c b/rq.c -o b/rq.o' % (P, F))
for cpu, flag, name in (('00', '-m68000', 'cpu_00'), ('20', '-m68020-60 -msoft-float', 'cpu_20')):
    o = []
    for f in ['cpu.c', 'libc.c'] + ['b/%s.c' % m if m in ('layer3', 'synth') else 'ext/libmad/%s.c' % m for m in MAD]:
        t = 'b/%s_%s.o' % (os.path.basename(f)[:-2], cpu); o.append(t); sh('%sgcc %s %s -Iext/libmad -c %s -o %s' % (P, flag, F, f, t))
    sh('%sld -r %s -o b/set%s.o && %sobjcopy --redefine-sym cpu_set=%s --keep-global-symbol=%s b/set%s.o' % (P, ' '.join(o), cpu, P, name, name, cpu))
    assert not [l for l in subprocess.check_output(P + 'nm -u b/set%s.o' % cpu, shell=True, text=True).split() if l not in ('U', 'BSIN', 'rq_table')]; sets.append('b/set%s.o' % cpu)
sh('%sgcc -m68020-60 -mhard-float -O2 -ffast-math -ffreestanding -fomit-frame-pointer -c fpu.c -o b/fpu.o' % P)
sh('%sgcc -m68000 %s -DLOADER -c libc.c -o b/libc.o' % (P, F))      # without malloc: only libmad asks for it, and has its own
sh('%sgcc -m68000 %s -c hd.c -o b/hd.o' % (P, F.replace('-O2', '-Os')))
sh('%sgcc -m68000 %s -fno-inline-functions -fno-inline-small-functions -fno-inline-functions-called-once -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -mtune=68020-60 -falign-functions=16 -falign-loops=16 -c dhry21.c -o b/dhry21.o && %sobjcopy --redefine-sym __mulsi3=mul21 b/dhry21.o' % (P, F, P))      # as xSysInfo is compiled
sh('gcc -O2 -w -o b/pack pack.c')
rows = re.findall(r'\{([^{}]*)\},?\s*//', open('ext/font8x8_basic.h').read()); assert len(rows) == 128; open('b/barfont.h', 'w').write('static const u8 BARFONT[95][8] = { %s };\n' % ', '.join('{ %s }' % ', '.join(str(int('{:08b}'.format(int(v, 16))[::-1], 2)) for v in r.split(',')) for r in rows[32:127]))
def ahead(p, start):        # the program is unpacked within its own memory, its packed form at the end of that: does the one ever reach the other?
    i = out = 0
    def more(n):
        nonlocal i
        if n == 15:
            while True:
                n += p[i]; i += 1
                if p[i - 1] != 255: break
        return n
    while True:
        t = p[i]; i += 1; n = more(t >> 4); i += n; out += n; assert out <= start + i, (out, start + i)
        d = p[i] << 8 | p[i + 1]; i += 2
        if not d: return
        out += more(t & 15) + 4; assert out <= start + i, (out, start + i)
def disk(out, define, assets, song=b''):
    sh('%sgcc -m68000 %s %s -Wall -Wno-misleading-indentation -Wno-parentheses -c main.c -o b/main.o' % (P, F.replace(' -w', ''), define)); sh('%sas -m68000 glue.s -o b/glue.o && %sas -m68000 parts.s -o b/parts.o' % (P, P)); im = []
    for n, base in enumerate((0, 0x01230000)):
        sh('%sld --defsym=BASE=%d -z noexecstack --no-check-sections --no-warn-rwx-segments -T link.ld -o b/i%d.elf b/glue.o b/main.o b/hd.o b/libc.o b/fpu.o b/parts.o b/rq.o %s && %sobjcopy -O binary -j .image b/i%d.elf b/i%d.raw' % (P, base, n, ' '.join(sets + ([] if define else ['b/dhry21.o'])), P, n, n)); im.append(open('b/i%d.raw' % n, 'rb').read())
    end = [int(l.split()[0], 16) for l in subprocess.check_output(P + 'nm b/i0.elf', shell=True, text=True).splitlines() if l.endswith(' _end')][0]
    a, z = (x + bytes(-len(x) % 4) for x in im); rel, last, i = [], 0, 0
    while i < len(a):
        if a[i:i + 2] != z[i:i + 2]:
            assert struct.unpack('>I', z[i:i + 4])[0] - struct.unpack('>I', a[i:i + 4])[0] & 0xffffffff == 0x01230000, hex(i); d = i - last
            while d >= 0xfffe: rel.append(0xfffe); d -= 0xfffe
            rel.append(d); last = i; i += 4
        else: i += 2
    pay = a + struct.pack('>%dH' % (len(rel) + 1), *rel, 0); pay += bytes(-len(pay) % 512); main = max(end, len(pay)) + 15 & ~15; open('b/pay.in', 'wb').write(pay); sh('b/pack b/pay.in b/pay.out'); packed = open('b/pay.out', 'rb').read(); ahead(packed, main - (len(packed) + 511 & ~511)); packed += bytes(-len(packed) % 512); assets += bytes(-len(assets) % 512)
    assert main <= 493000, 'too much for an A500 with 1 MB: %d' % main      # its largest free piece, 483 KB, with a hard drive
    d = dict(MAINSIZE=main, MAINLOAD=len(packed), IMAGESIZE=len(a), ASSETSIZE=len(assets), SONGSIZE=len(song), SONGLESS=min(len(song), len(tune) + 11000 + 511 & ~511), CHUNK=11264); size = 0; d_ = dict(d)
    for n in range(2):        # the second time it knows how long it is
        sh('%sgcc -m68000 -mpcrel %s %s %s -DBOOTLOAD=%d -c load.c -o b/load_c.o && %sgcc -m68000 -mpcrel %s -DLOADER -c libc.c -o b/load_l.o && %sas -m68000 load.s -o b/load_s.o' % (P, F, '' if define else '-DHD', ' '.join('-D%s=%dUL' % q for q in d.items()) + " '-DVERSION=\"%s\"'" % VER + " '-DTITLE=\"%s\"'" % ('RETRO32 PARTICLES' if define else 'RETROBENCH32'), 1024 + size, P, F, P)); raw = []
        for base in (0, 0x01230000): sh('%sld -z noexecstack --no-warn-rwx-segments -Ttext 0x%x -T load.ld -o b/load.elf b/load_s.o b/load_c.o b/load_l.o && %sobjcopy -O binary -j .text b/load.elf b/load.bin' % (P, base, P)); raw.append(open('b/load.bin', 'rb').read())
        assert raw[0] == raw[1], 'an absolute address in the loader'; loader = raw[0] + bytes(-len(raw[0]) % 512); size = len(loader)
    top = [int(l.split()[0], 16) for l in subprocess.check_output(P + 'nm b/load.elf', shell=True, text=True).splitlines() if l.endswith(' _end')][0] - 0x01230000; print('packed %d' % len(packed)); assert top <= 0xd000, top       # from 0x3000 on; the look at the drives (hd.c) uses the chip memory from 0x10000 on
    sh('%sas -m68000 --defsym CHIPSIZE=262144 --defsym LOADSIZE=%d boot.s -o b/boot.o && %sobjcopy -O binary -j .text b/boot.o b/boot.bin' % (P, size, P))
    b = bytearray(open('b/boot.bin', 'rb').read()); assert len(b) <= 1024, len(b); b += bytes(1024 - len(b)); s = 0
    for (v,) in struct.iter_unpack('>I', b):
        s += v
        if s > 0xffffffff: s = (s & 0xffffffff) + 1
    b[4:8] = struct.pack('>I', ~s & 0xffffffff); d = bytes(b) + loader + packed + assets + song; assert len(d) <= 901120, len(d); open(out, 'wb').write(d + bytes(901120 - len(d)))
    if not define:      # the same as a program for the hard drive: one piece of code that needs no relocation, and behind it what the disk holds
        off, was = 65536, 0
        while off != was:
            was = off
            h = dict(d_, BOOTLOAD=off, HOSTSIZE=off + len(packed) + len(assets) + len(song), CHIPSIZE=262144); D = ' '.join('-D%s=%dUL' % q for q in h.items()) + " -DHOSTED -DHD '-DVERSION=\"%s\"' '-DTITLE=\"RETROBENCH32\"'" % VER
            sh('%sgcc -m68000 -mpcrel %s %s -c load.c -o b/host_l.o && %sgcc -m68000 -mpcrel %s %s -c host.c -o b/host_h.o && %sas -m68000 --defsym HOSTED=1 load.s -o b/load_s.o' % (P, F, D, P, F, D, P)); raw = []
            for base in (0, 0x01230000): sh('%sld -z noexecstack --no-warn-rwx-segments -Ttext 0x%x -T load.ld -o b/host.elf b/load_s.o b/host_l.o b/host_h.o b/load_l.o && %sobjcopy -O binary -j .text b/host.elf b/host.bin' % (P, base, P)); raw.append(open('b/host.bin', 'rb').read())
            assert raw[0] == raw[1], 'an absolute address in the program'; code = raw[0] + bytes(-len(raw[0]) % 4); room = [int(l.split()[0], 16) for l in subprocess.check_output(P + 'nm b/host.elf', shell=True, text=True).splitlines() if l.endswith(' _end')][0] - 0x01230000 + 3 >> 2
            hunk = struct.pack('>7I', 0x3f3, 0, 1, 0, 0, room, 0x3e9) + struct.pack('>I', len(code) >> 2) + code + struct.pack('>12I', 0x3f2, 0x3f5, 1, *[0] * 9); off = len(hunk)      # an overlay: AmigaDOS stops reading there and leaves the file open for us
        open(out[:-4], 'wb').write(hunk + packed + assets + song); print('%s: a program of %d' % (out[:-4], off + len(packed) + len(assets) + len(song)))
    odd = [l for o in ('main', 'hd', 'libc', 'dhry21') + (() if define else ('host_l', 'host_h')) for l in subprocess.check_output('%sobjdump -d b/%s.o' % (P, o), shell=True, text=True).splitlines() if re.search(r'\t(move(?!p)|clr|add|sub|cmp|tst|and|or|eor|not|neg)[a-z]*[lw] .*%(sp|fp)@\(-?\d*[13579]\)', l)]; assert not odd, odd      # gcc has been seen to do this: a 68000 stops there
    os.rename('b/i0.elf', 'b/%s.elf' % out[:-4]); os.rename('b/i0.raw', 'b/%s.raw' % out[:-4]); print('loader', size, 'boot', len(open('b/boot.bin', 'rb').read())); print('%s: program %d, all in all %d, data %d, disk %d' % (out, len(a), main, len(assets), len(d)))
open('b/pack.in', 'wb').write((open('main.c', 'rb').read() + open('cpu.c', 'rb').read() + open('ext/libmad/layer3.c', 'rb').read())[:32768] + open('b/film.cdxl', 'rb').read()[:16384]); sh('b/pack b/pack.in b/pack.out')
if not os.path.exists('b/song.mp3'): sh('ffmpeg -loglevel error -y -ss %s -map 0:a -c copy -map_metadata -1 -write_xing 0 -id3v2_version 0 b/song.mp3' % ('30 -t 28.8 -i song.mp3' if os.path.exists('song.mp3') else '0 -t 28.8 -stream_loop 6 -i b/m.mp3'))
tune = open('b/lofi.bin', 'rb').read()      # the instruments of the demo's music
song = tune + open('b/song.mp3', 'rb').read() + bytes(16); song += bytes(-len(song) % 512)
if DBG:         # Karl's picture for this version: 320 x 256 in 8 colours, as an Amiga shows it
    from PIL import Image
    pic = Image.open('debug.png').convert('RGB'); px = list(pic.getdata()); many = sorted(set(px), key=lambda c: (-px.count(c), c)); assert pic.size == (320, 256) and len(many) == 8 and many[0] == (0, 0, 0), len(many)
    pal = [many[i] for i in (0, 1, 2, 4, 3, 5, 6, 7)]        # the most frequent colours are in one plane only: less to draw
    n = [pal.index(p) for p in px]; open('b/title.in', 'wb').write(bytes(sum((n[at + k] >> plane & 1) << 7 - k for k in range(8)) for plane in range(3) for at in range(0, 81920, 8))); sh('b/pack b/title.in b/title.out')
    open('b/title.h', 'w').write('static const u32 TITLEPAL[8] = { %s };\nstatic const u8 TITLE[] __attribute__((aligned(4))) = { %s };\n' % (','.join('0x%02x%02x%02x' % p for p in pal), ','.join(map(str, open('b/title.out', 'rb').read()))))
parts = [open('b/film.cdxl', 'rb').read(), open('b/pack.out', 'rb').read(), open('b/logos.lz', 'rb').read()]; at = 8 * len(parts); head = body = b''
for p in parts: head += struct.pack('>II', at, len(p)); q = p + bytes(-len(p) % 4); body += q; at += len(q)
disk('RetroBench32.adf', '', head + body, song)
tune += bytes(-len(tune) % 512)
if not DBG: disk('particles.adf', '-DPARTDEMO', bytes(512), tune)

# the disks with their version in the name: this is how they are given to people
import shutil
for n in ('RetroBench32',) if DBG else ('RetroBench32', 'particles'): shutil.copy(n + '.adf', 'b/%s-%s%s.adf' % (n, VER, '-debug' * DBG))
