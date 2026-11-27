import struct
with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()
TEXT_RAW=0x400; TEXT_RVA=0x1000; TEXT_SIZE=0x91da00
text=data[TEXT_RAW:TEXT_RAW+TEXT_SIZE]
def guest(off): return 0x400000+TEXT_RVA+off

addr = struct.pack('<I', 0x11fd0b4)
# mov ecx,[0x11fd0b4] = 8B 0D <addr>
load_ecx = bytes([0x8B,0x0D]) + addr
# also possible: mov eax,[0x11fd0b4]=A1 addr ; mov edx,[0x11fd0b4]=8B15 addr, etc.
loads = {
 'ecx': bytes([0x8B,0x0D])+addr,
 'eax': bytes([0xA1])+addr,
 'edx': bytes([0x8B,0x15])+addr,
 'ebx': bytes([0x8B,0x1D])+addr,
 'esi': bytes([0x8B,0x35])+addr,
 'edi': bytes([0x8B,0x3D])+addr,
}
# after loading reg R, code does mov R2,[R] then call [R2+0xc4]
# call [reg+0xc4] encodings
callc4 = {}
for i,(rn,b8) in enumerate([('eax',0x90),('ecx',0x91),('edx',0x92),('ebx',0x93),('ebp',0x95),('esi',0x96),('edi',0x97)]):
    callc4[rn]=bytes([0xFF,b8,0xC4,0x00,0x00,0x00])

results=[]
for loadreg, pat in loads.items():
    idx=0
    while True:
        idx=text.find(pat, idx)
        if idx==-1: break
        # window after load: look for call [anyreg+0xc4] within 120 bytes
        win = text[idx:idx+120]
        # also require a 'mov X,[loadreg]' (vtable fetch): modrm 8B (reg<<3) loadreg ; mod=00 rm=loadreg
        # e.g., loadreg=ecx -> mov eax,[ecx] = 8B 01 ; mov edx,[ecx]=8B 11 ; mov esi,[ecx]=8B 31
        for callreg, cpat in callc4.items():
            cpos = win.find(cpat)
            if cpos==-1: continue
            # verify a vtable fetch from loadreg appears before cpos
            found_fetch = False
            # mov callreg,[loadreg]: 8B modrm where mod=00, rm=loadreg(1), reg=callreg
            regbits={'eax':0,'ecx':1,'edx':2,'ebx':3,'ebp':5,'esi':6,'edi':7}
            rm={'eax':0,'ecx':1,'edx':2,'ebx':3,'ebp':5,'esi':6,'edi':7}[loadreg]
            modrm = 0x00 | (regbits[callreg]<<3) | rm
            fetch = bytes([0x8B, modrm])
            fpos = win.find(fetch)
            if 0 <= fpos < cpos:
                found_fetch = True
            results.append((guest(idx), loadreg, guest(idx+cpos), callreg, found_fetch, fetch.hex()))
        idx += 1

print(f"=== [0x11fd0b4] load followed by call [reg+0xc4] within 120B: {len(results)} ===")
for g_load, lreg, g_call, creg, ok, fetch in results:
    mark = "  <== vtable-fetch present" if ok else "  (no fetch between)"
    print(f"  load [{lreg}=0x11fd0b4] at 0x{g_load:08x} -> call [{creg}+0xc4] at 0x{g_call:08x}{mark} (fetch {fetch})")

if not results:
    print("None. Try wider window / different caching (member field).")
