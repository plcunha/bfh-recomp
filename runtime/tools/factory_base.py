import struct
with open('/root/bfh-work/poc/game/bfheroes.exe','rb') as f: data=f.read()
def g2f(g):
    rva=g-0x400000
    if 0x1000<=rva<0x1000+0x91da00: return rva-0x1000+0x400
    if 0x91f000<=rva<0x91f000+0x3d1c00: return rva-0x91f000+0x91de00
    if 0xcf1000<=rva<0xcf1000+0x65a00: return rva-0xcf1000+0xcefa00
    return None
def istext(v): return 0x401000<=v<0x91ea00
def isrdata(v): return 0x91f000<=v<0xcf0ae6
def isvtlike(v): return istext(v) or isrdata(v)

factory=0xe1e96c
# Walk backward to find start of contiguous "pointer-ish" run (all entries isvtlike or 0).
fo=g2f(factory)
i=0
while True:
    off=fo-(i+1)*4
    if off<0: break
    v=struct.unpack('<I',data[off:off+4])[0]
    if not (isvtlike(v) or v==0): 
        break
    i+=1
base=factory-i*4
print(f"factory at 0x{factory:x}; contiguous pointer-run back {i} entries -> base candidate 0x{base:x}")
print(f"  base-4 entry = 0x{struct.unpack('<I',data[g2f(base)-4:g2f(base)])[0]:08x}")

# Show the table from base for 90 slots, mark code(rdata?) 
fo=g2f(base)
print(f"  dumping from base 0x{base:x} (file 0x{fo:x}):")
for k in range(0,90):
    off=fo+k*4
    if off+4>len(data):break
    v=struct.unpack('<I',data[off:off+4])[0]
    sec='txt' if istext(v) else ('rd ' if isrdata(v) else ('NULL' if v==0 else '   '))
    mk=' <<< FACTORY' if v==0x74e45f else ''
    if k<6 or v==0x74e45f or istext(v)==False or k%1==0 and (k<8):
        pass
    print(f"   +0x{k*4:03x}[{k:2d}] 0x{v:08x} {sec}{mk}")
