import struct
with open('/root/bfh-work/poc/game/bfheroes.exe','rb') as f: data=f.read()
TEXT_RAW=0x400;TEXT_RVA=0x1000;TEXT_SIZE=0x91da00
text=data[TEXT_RAW:TEXT_RAW+TEXT_SIZE]
def guest(off): return 0x400000+TEXT_RVA+off
addr=struct.pack('<I',0x11fd0b4)
load_ecx=bytes([0x8B,0x0D])+addr
# call [eax+0x38] = FF 90 38 00 00 00 ; also edx+0x38 = FF 92 38..
calls={'eax':bytes([0xFF,0x90,0x38,0,0,0]),'edx':bytes([0xFF,0x92,0x38,0,0,0]),
       'ecx':bytes([0xFF,0x91,0x38,0,0,0]),'esi':bytes([0xFF,0x96,0x38,0,0,0])}
idx=0;hits=[]
while True:
    idx=text.find(load_ecx,idx)
    if idx==-1:break
    win=text[idx:idx+120]
    for reg,pat in calls.items():
        p=win.find(pat)
        if p!=-1:
            hits.append((guest(idx),reg,guest(idx+p)))
    idx+=1
print(f"callers of engine([0x11fd0b4])->vt[0x38] (=setter 0x4f5290): {len(hits)}")
for gl,reg,gc in hits:
    print(f"  load@0x{gl:08x} -> call [{reg}+0x38] @0x{gc:08x}")

# Also find the immediate setter function 0x4f5290 references (as vtable value) - to see if any object vtable has it
imm=struct.pack('<I',0x004f5290)
i=0;cnt=0
print("\n0x4f5290 as stored dword (vtable entries):")
while True:
    i=data.find(imm,i)
    if i==-1:break
    rva=i-0x400+0x1000 if 0x400<=i<0x400+0x91da00 else (i-0x91de00+0x91f000 if 0x91de00<=i<0x91de00+0x3d1c00 else i)
    print(f"  file 0x{i:x} guest 0x{0x400000+rva:x}")
    i+=1;cnt+=1
    if cnt>12:break
