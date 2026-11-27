import struct
with open('/root/bfh-work/poc/game/bfheroes.exe','rb') as f: data=f.read()
sections={'.text':(0x400,0x1000,0x91da00),'.rdata':(0x91de00,0x91f000,0x3d1c00),
          '.data':(0xcefa00,0xcf1000,0x65a00),'.idata':(0xd55400,0xeb8000,0x8600),'.rsrc':(0xd5da00,0xec1000,0x1400)}
def where(raw):
    for n,(ro,rv,sz) in sections.items():
        if ro<=raw<ro+sz: return n, raw-ro+rv
    return '?',raw
for val,name in [(0x00e1e864,'sceneMgr vtable'),(0x00e1e96c,'factory slot loc'),(0x00e1eb3c,'Camera vtable'),(0x00e06444,'PCO main vt')]:
    imm=struct.pack('<I',val);idx=0;c=0
    print(f"=== {name} 0x{val:x} stored as dword anywhere ===")
    while True:
        idx=data.find(imm,idx)
        if idx==-1 or c>=12:break
        sec,rva=where(idx)
        print(f"  file 0x{idx:x} ({sec} rva 0x{rva:x})")
        idx+=1;c+=1
    if c==0: print("  (none)")
# also: does 0xe1e864 region look like a vtable? dump 6 dwords at its file offset in rdata
def g2f(g):
    rva=g-0x400000
    if 0x91f000<=rva<0x91f000+0x3d1c00: return rva-0x91f000+0x91de00
    return None
fo=g2f(0xe1e864)
print(f"\n[0xe1e864] file 0x{fo:x} first 12 dwords:")
for i in range(12):
    print(f"  +0x{i*4:x}: 0x{struct.unpack('<I',data[fo+i*4:fo+i*4+4])[0]:08x}")
