import struct
d=open('/root/bfh-work/poc/game/bfheroes.exe','rb').read()
off=struct.unpack_from('<I',d,0x3C)[0]
n=struct.unpack_from('<H',d,off+6)[0]
opt=struct.unpack_from('<H',d,off+20)[0]
base=struct.unpack_from('<I',d,off+24+28)[0]
sh=off+24+opt
secs=[]
for i in range(n):
    b=sh+i*40
    nm=d[b:b+8].rstrip(b'\x00').decode('latin1')
    vs,va,rs,ro=struct.unpack_from('<IIII',d,b+8)
    secs.append((nm,base+va,vs,rs,ro))
def va2off(va):
    for nm,sva,vs,rs,ro in secs:
        if sva<=va<sva+max(vs,rs): return ro+(va-sva)
def rd32(va):
    o=va2off(va); return struct.unpack_from('<I',d,o)[0] if o is not None else None
import sys
vt=int(sys.argv[1],16)
lim=int(sys.argv[2],0) if len(sys.argv)>2 else 0x120
for s in range(0,lim,4):
    v=rd32(vt+s)
    print(f"  vt+0x{s:03x} [slot {s//4:3d}] = 0x{v:08x}")
