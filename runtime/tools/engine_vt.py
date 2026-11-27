import struct
with open('/root/bfh-work/poc/game/bfheroes.exe','rb') as f: data=f.read()
def g2f(g):
    rva=g-0x400000
    if 0x1000<=rva<0x1000+0x91da00: return rva-0x1000+0x400
    if 0x91f000<=rva<0x91f000+0x3d1c00: return rva-0x91f000+0x91de00
    if 0xcf1000<=rva<0xcf1000+0x65a00: return rva-0xcf1000+0xcefa00
    return None
# engine vtable 0xd707ac
g=0xd707ac; fo=g2f(g)
print(f"engine vtable 0x{g:x} file 0x{fo:x}")
targets={0x4f528c:'getter(sceneMgr)',0x4f5290:'setter(sceneMgr)',0x4f59e7:'vt[0xc4] thunk',0x4f537c:'vt[0x2c]',0x4f636b:'vt[0x60]'}
for i in range(0,120):
    off=fo+i*4
    if off+4>len(data):break
    v=struct.unpack('<I',data[off:off+4])[0]
    tag=targets.get(v,'')
    if tag or i<12:
        print(f"  +0x{i*4:03x}[{i:2d}] = 0x{v:08x}  {tag}")
