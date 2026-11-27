import struct
with open('/root/bfh-work/poc/game/bfheroes.exe','rb') as f: data=f.read()
TEXT_RAW=0x400;TEXT_RVA=0x1000;TEXT_SIZE=0x91da00
text=data[TEXT_RAW:TEXT_RAW+TEXT_SIZE]
def guest(off): return 0x400000+TEXT_RVA+off

# look for immediate 0x00e1e864 (scene-mgr vtable) stored anywhere as imm32
for val,name in [(0x00e1e864,'sceneMgr-vt 0xe1e864'),(0x00e1eb3c,'Camera-vt 0xe1eb3c'),(0x00e1ed2c,'0xe1ed2c')]:
    imm=struct.pack('<I',val)
    idx=0;c=0
    print(f"=== {name} as immediate ===")
    while True:
        idx=text.find(imm,idx)
        if idx==-1 or c>=10:break
        # context 8 bytes before
        ctx=text[max(0,idx-10):idx+6]
        print(f"  at guest 0x{guest(idx):08x}: ...{ctx.hex()}")
        idx+=1;c+=1
    if c==0: print("  (none in .text)")

# find who writes [reg+0x6c] near a store of the scene-mgr pointer is hard; 
# instead: which functions reference 0xe1e864 at all (vtable) -> the ctor
# Search rodata rva not needed; immediate store is the ctor. If none, vtable may be copied via memcpy.
