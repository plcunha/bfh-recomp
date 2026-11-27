import struct
with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()

# .text: raw=0x400, RVA=0x1000, size=0x91da00
TEXT_RAW = 0x400
TEXT_RVA = 0x1000
TEXT_SIZE = 0x91da00
text = data[TEXT_RAW:TEXT_RAW+TEXT_SIZE]

def rva_of(off_in_text):
    return TEXT_RVA + off_in_text

def guest_of(off_in_text):
    return 0x400000 + TEXT_RVA + off_in_text

# ModRM reg for FF /2 call r/m32: modrm = 10 reg 100 (mod=10 -> disp32)
# call [reg+0xc4]: FF modrm disp32 ; modrm=0x80|(reg<<3)|rm where mod=10 (0x80)
# eax=0,ecx=1,edx=2,ebx=3,esp=4,ebp=5,esi=6,edi=7
regnames={0:'eax',1:'ecx',2:'edx',3:'ebx',5:'ebp',6:'esi',7:'edi'}
# ff 90 c4 00 00 00 etc.
candidates=[]
for reg in regnames:
    seq = bytes([0xFF, 0x90 | (reg<<3), 0xC4, 0x00, 0x00, 0x00])
    idx = 0
    while True:
        idx = text.find(seq, idx)
        if idx == -1: break
        candidates.append((idx, regnames[reg], 'call'))
        idx += 1

print(f"Total 'call [reg+0xc4]' sites: {len(candidates)}")

# For each, scan backward up to 120 bytes for 'mov <reg>, [0x11fd0b4]'
# encodings moving [0x11fd0b4] into reg:
#   A1 imm32 (->eax) : A1 B4 D0 1F 01
#   8B modrm: mov reg, [disp32], modrm = 00 (reg<<3) 101
#     eax:8B 05, ecx:8B 0D, edx:8B 15, ebx:8B 1D, ebp:8B 2D, esi:8B 35, edi:8B 3D
addr_bytes = struct.pack('<I', 0x11fd0b4)
moval={
 'eax': bytes([0xA1]),
 'ecx': bytes([0x8B,0x0D]),
 'edx': bytes([0x8B,0x15]),
 'ebx': bytes([0x8B,0x1D]),
 'ebp': bytes([0x8B,0x2D]),
 'esi': bytes([0x8B,0x35]),
 'edi': bytes([0x8B,0x3D]),
}

hits=[]
for off, reg, _ in candidates:
    lo = max(0, off-160)
    prev = text[lo:off]
    m = moval[reg]
    # search for 'm <reg>, [0x11fd0b4]' in prev
    # for eax A1 form:
    if reg=='eax':
        pat = m + addr_bytes
    else:
        pat = m + addr_bytes
    pos = prev.rfind(pat)
    if pos != -1:
        hits.append((guest_of(off), reg, guest_of(lo+pos)))

print(f"\nSites where the SAME reg was loaded from [0x11fd0b4] within 160 bytes BEFORE:")
for call_g, reg, load_g in hits:
    print(f"  call [0x{0:0x}]".format() if False else f"  at guest 0x{call_g:08x}:  (loaded [0x11fd0b4]->{reg} at 0x{load_g:08x})")

if not hits:
    print("  (none — the caller may load the game object into a different reg, or reload)")
    # loosen: any 'mov reg,[0x11fd0b4]' anywhere in containing function is hard; 
    # just print call sites and their addresses for manual follow-up
    print("  All call [reg+0xc4] sites (guest addr):")
    for off, reg, _ in candidates:
        print(f"    0x{guest_of(off):08x}  [{reg}+0xc4]")
