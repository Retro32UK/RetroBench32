# The two logos as masks for the particle demo: b/logos.h. Retro32's without the Christmas hat, SPAG's letters and its A apart.
from PIL import Image, ImageDraw
import numpy as np
W = 128
def pack(name, m, box, w=W):
    m = Image.fromarray((m * 255).astype(np.uint8)).crop(box); h = round(w * m.height / m.width); a = np.array(m.resize((w, h), Image.LANCZOS)) > 110
    Image.fromarray((a * 255).astype(np.uint8)).save('b/%s.png' % name.lower())
    return '#define %s_H %d\nstatic const unsigned char %s[]={%s};\n' % (name, h, name, ','.join(map(str, np.packbits(a, axis=1).ravel()))), a.mean()
im = Image.open('retro32.png').convert('RGBA'); a = np.array(im).astype(int); m = ((a[..., :3].min(2) > 128) & (a[..., 3] > 128)).astype(np.uint8)
m[:, 291:] = 0; i = Image.fromarray(m); d = ImageDraw.Draw(i)
G = lambda x0, x1, y0, y1: d.rectangle([285 + x0 / 5, 30 + y0 / 5, 284 + x1 / 5, 29 + y1 / 5], fill=1)
for q in ((40, 450, 262, 307), (40, 495, 307, 352), (313, 495, 352, 440), (178, 450, 440, 530), (313, 495, 530, 620), (40, 495, 620, 667), (40, 450, 667, 712),
          (530, 935, 262, 307), (530, 980, 307, 352), (800, 980, 352, 440), (575, 980, 440, 485), (530, 935, 485, 530), (530, 710, 530, 620), (530, 980, 620, 712)): G(*q)
m = np.array(i).astype(float); ys, xs = np.nonzero(m); print(xs.min(), xs.max(), ys.min(), ys.max())
out = [pack('LOGO_R', m, (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))]
a = np.array(Image.open('spag.png').convert('RGBA')).astype(int); op = a[..., 3] > 128; r, b = a[..., 0], a[..., 2]
o = op & (r > 200) & (b < 120); u = op & (b > 130) & (r < 90); o[172:] = 0; u[172:] = 0; ys, xs = np.nonzero(o | u); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1); print(box)
out += [pack('LOGO_S', o.astype(float), box), pack('LOGO_A', u.astype(float), box)]
a = np.array(Image.open('nivrig.png').convert('RGB')).astype(int); dark = (a.max(2) < 128); blue = (a[..., 2] > 180) & (a[..., 0] < 110); ys, xs = np.nonzero(dark | blue); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1); print('nivrig', box)
out += [pack('LOGO_N', dark.astype(float), box, 256)]          # the letters of Nivrig Games; its squares are drawn by demo.c
a = np.array(Image.open('addict.png').convert('RGBA')).astype(int); op = a[..., 3] > 128; r, g = a[..., 0], a[..., 1]; red = op & (r > 180) & (g < 60); gold = op & (r > 170) & (g > 140) & (a[..., 2] < 120); ys, xs = np.nonzero(red | gold); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1); print('addict', box)
out += [pack('LOGO_D', red.astype(float), box, 192), pack('LOGO_G', gold.astype(float), (300, 126, 780, 274), 120)]           # Amiga Addict: the letters, the star behind them
a = np.array(Image.open('netsupport.png').convert('RGB')).astype(int); on = a[..., 0] < 120; ys, xs = np.nonzero(on); cut = 208; n = (np.nonzero(on[:, cut:].any(0))[0][0] + cut, ys.min(), xs.max() + 1, ys.max() + 1); l = (xs.min(), ys.min(), cut - 10, ys.max() + 1); tt = np.nonzero(on[:, cut:].any(1))[0]; print('netsupport', l, n, 'letters down by', (tt[0] + tt[-1] - n[1] - n[3]) / 2 * 208 / (n[2] - n[0]))
out += [pack('LOGO_T', on.astype(float), (n[0], tt[0], n[2], tt[-1] + 1), 208), pack('LOGO_B', on.astype(float), l, 48)]          # NetSupport: the letters, the bulb
a = np.array(Image.open('c247.png').convert('RGB')).astype(int); white = a.min(2) > 150; cyan = (a[..., 2] > 170) & (a[..., 0] < 110); ys, xs = np.nonzero(white | cyan); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1); cx = np.nonzero(cyan)[1].max() + 1; tt = np.nonzero(white.any(1))[0]; print('247', box, cx, 'letters down by', (tt[0] + tt[-1] - box[1] - box[3]) / 2 * 192 / (box[2] - box[0]))
out += [pack('LOGO_C', white.astype(float), (box[0], tt[0], box[2], tt[-1] + 1), 192), pack('LOGO_L', cyan.astype(float), (xs.min(), ys.min(), cx, ys.max() + 1), 120)]        # 247 connect: the letters, the loop
a = np.array(Image.open('jmc.png').convert('L')).astype(int); on = a < 110; ys = np.nonzero(on.mean(1) > .05)[0]; xs = np.nonzero(on.mean(0) > .05)[0]; box = (xs[0], ys[0], xs[-1] + 1, ys[-1] + 1); print('jmc', box); out += [pack('LOGO_J', on.astype(float), box, 128)]
on = np.array(Image.open('outrun.png').convert('L')) < 128; ys, xs = np.nonzero(on); out += [pack('LOGO_O', on.astype(float), (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1), 160)]
a = np.array(Image.open('terriblefire.png').convert('RGBA')).astype(int); op = a[..., 3] > 128; black = op & (a[..., :3].max(2) < 70); hot = op & ~black; g = a[..., 1]          # TerribleFire: from outside to inside, and the chip with its smoke
from PIL import ImageFilter
rim = black & ~(np.array(Image.fromarray((black * 255).astype(np.uint8)).filter(ImageFilter.MinFilter(25))) > 128); ys, xs = np.nonzero(op); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1)
out += [pack(n, m.astype(float), box, 96) for n, m in (('LOGO_F', hot & (g < 135)), ('LOGO_H', hot & (g >= 135)), ('LOGO_K', rim))]
a = np.array(Image.open('drb.png').convert('RGBA')).astype(int); on = (a[..., 3] > 128) & (a[..., :3].max(2) - a[..., :3].min(2) > 9) & (a[..., :3].max(2) > 60); on = np.array(Image.fromarray((on * 255).astype(np.uint8)).filter(ImageFilter.MedianFilter(9)).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.MinFilter(9))) > 128
on[337:384, 674:703] = True          # a leg of the T is grey
ys, xs = np.nonzero(on); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1); print('digital retro bay', box); out += [pack('LOGO_Y', on.astype(float), box, 192)]          # Digital Retro Bay: the coloured part of the letters
# the same as an icon for the menu: 48 x 29 points of 640 x 256, two bits each: nothing, red, gold, dark; orange is red and gold in turn
ic = Image.open('terriblefire.png').convert('RGBA').resize((44, 28), Image.BOX); q = np.array(ic).astype(int); rows = []
for y in range(28):
    v = 0
    for x in range(48):
        r, gg, b, al = q[y, x] if x < 44 else (0, 0, 0, 0); c = 0 if al < 110 else 3 if r < 120 else 1 if gg < 105 + 60 * ((x + y) & 1) else 2; v = v << 2 | c
    rows.append(v)
ICON = 'static const u32 TFICON[28][3] = { %s };\n' % ', '.join('{ 0x%08x, 0x%08x, 0x%08x }' % (v >> 64, v >> 32 & 0xffffffff, v & 0xffffffff) for v in rows)
open('b/tficon.h', 'w').write(ICON)
# all of them in one piece, every line as what is different from the one above, and packed
import subprocess, re
raw, at, h = b'', 0, ''; lines = []
for (x, _) in out:
    m = re.match(r'#define (\w+)_H (\d+)\nstatic const unsigned char \w+\[\]=\{(.*)\};', x); d = np.array(list(map(int, m[3].split(','))), np.uint8).reshape(int(m[2]), -1); e = d.copy(); e[1:] ^= d[:-1]
    h += '#define %s_H %s\n#define %s (logos + %d)\n' % (m[1], m[2], m[1], at); lines.append((d.shape[1], at, d.size)); at += d.size; raw += e.tobytes()
open('b/logos.raw', 'wb').write(raw); subprocess.check_call('gcc -O2 -w -o b/pack pack.c && b/pack b/logos.raw b/logos.lz', shell=True); z = open('b/logos.lz', 'rb').read()
open('b/logos.h', 'w').write(h + '#define LOGOSIZE %d\nstatic const struct { u16 at, size; u8 w; } LINES[] = { %s };\n#ifdef PARTDEMO\nstatic const u8 LOGOS[] = { %s };\n#endif\n' % (at, ', '.join('{ %d, %d, %d }' % (a, n, w) for w, a, n in lines), ','.join(map(str, z)))); print('logos: %d bytes, packed %d' % (at, len(z)), [round(float(q), 2) for _, q in out])
