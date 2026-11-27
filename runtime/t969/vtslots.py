import struct,sys
d=open('/root/bfh-work/poc/game/bfheroes.exe','rb').read()
off=struct.unpack_from('<I',d,0x3C)[0]; n=struct.unpack_from('<H',d,off+6)[0]; opt=struct.unpack_from('<H',d,off+20)[0]
base=struct.unpack_from('<I',d,off+24+28)[0]; sh=off+24+opt; secs=[]
for i in range(n):
    b=sh+i*40; nm=d[b:b+8].rstrip(b'\x00').decode('latin1'); vs,va,rs,ro=struct.unpack_from('<IIII',d,b+8)
    secs.append((nm,base+va,vs,rs,ro))
def va2off(va):
    for nm,sva,vs,rs,ro in secs:
        if sva<=va<sva+max(vs,rs): return ro+(va-sva)
def off2va(o):
    for nm,sva,vs,rs,ro in secs:
        if ro<=o<ro+rs: return sva+(o-ro)
target=int(sys.argv[1],16)
pat=struct.pack('<I',target)
idx=0; hits=[]
while True:
    i=d.find(pat,idx)
    if i==-1: break
    hits.append(i); idx=i+1
for i in hits:
    va=off2va(i)
    print(f"ref at file 0x{i:x} va 0x{va:x} section {'rdata' if i>=0xc00000 else 'text'}")
