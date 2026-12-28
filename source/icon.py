import struct,sys
# the icon: 48 x 28, 2 planes, the TerribleFire-free Retro32 stripes over a chip outline; old style, for every Workbench
W,H=48,28; g=[[0]*W for _ in range(H)]
for y in range(H):
    for x in range(W):
        if y in (0,H-1) or x in (0,W-1): g[y][x]=1
        elif 4<=y<24:
            s=x-8+(y-4)//2-4+4
            k=(x-8+ (y-4)*6//10)//8; m=(x-8+(y-4)*6//10)%8
            if 1<=k<=4 and m<6: g[y][x]=(3,1,2,3)[k-1]
def planes(v):
    o=b''
    for p in (0,1):
        for r in v: n=0; 
        for r in v:
            n=0
            for c in r: n=n<<1|(c>>p&1)
            o+=n.to_bytes(6,'big')
    return o
gad=struct.pack('>IhhhhHHHIIIiIHI',0,0,0,W,H+1,4+1,3,1,1,0,0,0,0,0,0) if False else struct.pack('>I4h3H3IiIHI',0,0,0,W,H+1,4,3,1,1,0,0,0,0,0,0)
img=struct.pack('>5hIBBI',0,0,W,H,2,1,3,0,0)+planes(g)
d=struct.pack('>HH',0xe310,1)+gad+struct.pack('>BBIIiiIII',3,0,0,0,-2147483648,-2147483648,0,0,8192)
assert len(d)==78,len(d); open(sys.argv[1],'wb').write(d+img)
