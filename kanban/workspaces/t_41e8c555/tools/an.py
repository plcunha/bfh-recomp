#!/usr/bin/env python3
"""Analysis helper for bfheroes.exe: sections, read (incl. bss), xrefs, disasm, strings."""
import re, sys, struct
import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs

PE = '/root/bfh-work/recomp/bin/bfheroes.exe'
pe = pefile.PE(PE, fast_load=True)
IB = pe.OPTIONAL_HEADER.ImageBase
SECS = []
for s in pe.sections:
    SECS.append((IB + s.VirtualAddress, s.PointerToRawData, s.SizeOfRawData,
                 s.Misc_VirtualSize, s.Name.rstrip(b'\0').decode()))
RAW = open(PE, 'rb').read()
MD = Cs(CS_ARCH_X86, CS_MODE_32); MD.detail = True

def sec_of(va):
    for base, ptr, raw, vsz, name in SECS:
        if base <= va < base + max(raw, vsz):
            return (base, ptr, raw, vsz, name)
    return None

def rd(va, n):
    s = sec_of(va)
    if not s: return b''
    base, ptr, raw, vsz, name = s
    off = va - base
    if off >= raw:
        return b'\0' * n          # uninitialized part
    b = RAW[ptr + off: ptr + off + n]
    if len(b) < n:
        b += b'\0' * (n - len(b))
    return b

def cstr(va, maxn=160):
    b = rd(va, maxn)
    if not b: return ''
    z = b.split(b'\0')[0]
    if len(z) >= 3 and all(32 <= c < 127 for c in z):
        return z.decode()
    return ''

def annotate(op):
    out = ''
    for m in re.finditer(r'0x([0-9a-f]{5,8})', op):
        a = int(m.group(1), 16)
        s = cstr(a)
        if s and len(s) >= 4:
            out += f'   ; "{s}"'
            break
    return out

def disasm(va, n=0x100, quiet=False):
    code = rd(va, n)
    if not code:
        if not quiet: print(f'{va:x}: <no bytes>')
        return []
    res = []
    for i in MD.disasm(code, va):
        if not quiet:
            print(f'{i.address:08x}: {i.mnemonic:8s} {i.op_str}{annotate(i.op_str)}')
        res.append(i)
    return res

def xrefs(target, kinds=('code','data'), limit=200):
    """Find references to absolute address `target`."""
    pat = struct.pack('<I', target)
    hits = []
    for base, ptr, raw, vsz, name in SECS:
        blob = RAW[ptr:ptr+raw]
        start = 0
        while True:
            k = blob.find(pat, start)
            if k < 0: break
            va = base + k
            start = k + 1
            hits.append((name, va))
            if len(hits) >= limit: break
    return hits

def code_xrefs(target, limit=400):
    """Disassemble .text linearly; report instructions whose operand mentions target."""
    base, ptr, raw, vsz, name = SECS[0]
    code = RAW[ptr:ptr+raw]
    out = []
    for i in MD.disasm(code, base):
        for op in i.operands:
            if op.type == 3 or op.type == 1:  # IMM / MEM
                try:
                    v = op.imm if op.type == 3 else op.mem.disp
                except Exception:
                    continue
                if v == target:
                    out.append(i)
                    if len(out) >= limit: return out
    return out

def calls_to(target):
    """Direct call/jmp rel32 sites targeting `target`, plus data pointers."""
    base, ptr, raw, vsz, name = SECS[0]
    code = RAW[ptr:ptr+raw]
    out = []
    for i in range(len(code)-5):
        if code[i] in (0xE8, 0xE9):
            rel = struct.unpack('<i', code[i+1:i+5])[0]
            if base + i + 5 + rel == target:
                out.append((('call' if code[i]==0xE8 else 'jmp'), base+i))
    return out

def ptr_refs(target):
    return [('data', v) for n, v in xrefs(target)]
