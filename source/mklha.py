"""an .lha, files stored as they are: python3 mklha.py out.lha drawer file ..."""
import os,struct,sys,time
def crc(b):
    c=0
    for x in b:
        c^=x
        for _ in range(8): c=c>>1^0xa001 if c&1 else c>>1
    return c
T=[]
for i in range(256):
    c=i
    for _ in range(8): c=c>>1^0xa001 if c&1 else c>>1
    T.append(c)
def crc(b):
    c=0
    for x in b: c=c>>8^T[(c^x)&255]
    return c
out,d,*files=sys.argv[1:]; o=b''; t=time.localtime(); stamp=(t.tm_year-1980)<<25|t.tm_mon<<21|t.tm_mday<<16|t.tm_hour<<11|t.tm_min<<5|t.tm_sec//2
for f in files:
    b=open(f,'rb').read(); n=((d+'\\' if '/' not in d else d) + os.path.basename(f)).encode() if d else os.path.basename(f).encode()
    h=b'-lh0-'+struct.pack('<IIIBB',len(b),len(b),stamp,0,0)+bytes([len(n)])+n+struct.pack('<H',crc(b)); o+=bytes([len(h),sum(h)&255])+h+b
open(out,'wb').write(o+b'\0')
