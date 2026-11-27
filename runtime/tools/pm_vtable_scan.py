#!/usr/bin/env python3
"""Dump PlayerManager vtable 0xd707ac slots; disassemble each slot function and
report which ones reference setLocalPlayer (call [reg+0x38]) / createPlayer
(0x4f52e1 or call [reg+0xc0]) / write +0x6c."""
import struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

EXE='/root/bfh-work/poc/game/bfheroes.exe'
d=open(EXE,'rb').read()
def g2f(g):
    rva=g-0x400000
    return (rva-0x1000+0x400) if 0x1000<=rva<0x1000+0x91da00 else ((rva-0x91f000+0x91de00) if 0x91f000<=rva<0x91f000+0x3d1c00 else ((rva-0xcf1000+0xcefa00) if 0xcf1000<=rva<0xcf1000+0x65a00 else None))

md=Cs(CS_ARCH_X86, CS_MODE_32)
md.detail=True
VT=0xd707ac
vo=g2f(VT)
# read slots until we hit non-text
def is_text(v): return 0x401000<=v<0xd1f000
slots=[]
i=0
while True:
    v=struct.unpack('<I', d[vo+i*4:vo+i*4+4])[0]
    if not is_text(v): break
    slots.append((i,v)); i+=1
print(f'vtable 0x{VT:x}: {len(slots)} slots')
for i,v in slots:
    print(f'  +0x{i*4:03x} [{i:2d}] = 0x{v:08x}')

def disasm_fn(a, maxbytes=4000):
    fo=g2f(a)
    if fo is None: return None, []
    code=d[fo:fo+maxbytes]
    out=[]
    for ins in md.disasm(code, a):
        out.append(ins)
        if ins.mnemonic in ('ret','retf'): break
        if len(out)>1200: break
    return out, code

# For each slot function, disassemble and look for interesting patterns
print('\n=== per-slot scan (call [reg+0x38], write [reg+0x6c], call 0x4f52e1, call [reg+0xc0]) ===')
for i,v in slots:
    ins_list,_=disasm_fn(v)
    if not ins_list: continue
    flags=[]
    for ins in ins_list:
        o=ins.op_str.replace(' ','')
        if ins.mnemonic=='call' and ('+ 0x38]' in ins.op_str or '+0x38]' in ins.op_str or ', 0x38]' in ins.op_str):
            flags.append(f'call*+38@{ins.address:#x}({ins.op_str})')
        if ins.mnemonic=='call' and ('+ 0xc0]' in ins.op_str or '+0xc0]' in ins.op_str):
            flags.append(f'call*+c0@{ins.address:#x}')
        if ins.mnemonic=='call' and '0x4f52e1' in o:
            flags.append(f'CALLcreatePlayer@{ins.address:#x}')
        if ins.mnemonic=='call' and '0x4f5290' in o:
            flags.append(f'CALLsetLocalP@{ins.address:#x}')
        if ins.mnemonic in ('mov','movd') and ('+ 0x6c]' in ins.op_str or '+0x6c]' in ins.op_str):
            # only stores (dest is mem)
            if '0x6c]' in ins.op_str.split(',')[0]:
                flags.append(f'WR+6c@{ins.address:#x}')
    if flags:
        print(f'  slot +0x{i*4:03x}[{i:2d}] fn 0x{v:08x}: '+', '.join(flags))
