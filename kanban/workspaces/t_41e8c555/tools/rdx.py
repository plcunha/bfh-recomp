#!/usr/bin/env python3
"""Peek/disasm helper for RendDX9.dll (image base 0x10000000)."""
import re, sys, struct
import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
PE='/root/bfh-work/recomp/bin/RendDX9.dll'
pe=pefile.PE(PE,fast_load=True)
IB=pe.OPTIONAL_HEADER.ImageBase
SECS=[(IB+s.VirtualAddress, s.PointerToRawData, s.SizeOfRawData, s.Misc_VirtualSize, s.Name.rstrip(b'\0').decode()) for s in pe.sections]
RAW=open(PE,'rb').read()
MD=Cs(CS_ARCH_X86,CS_MODE_32); MD.detail=True
def sec_of(va):
    for b,p,r,v,n in SECS:
        if b<=va<b+max(r,v): return (b,p,r,v,n)
def rd(va,n):
    s=sec_of(va)
    if not s: return b''
    sb,sp,sr,sv,sn=s; off=va-sb
    if off>=sr: return b'\0'*n
    x=RAW[sp+off:sp+off+n]
    return x+b'\0'*(n-len(x))
def cstr(va,m=200):
    b=rd(va,m); z=b.split(b'\0')[0]
    return z.decode('latin-1') if len(z)>=3 and all(32<=c<127 for c in z) else ''
def annotate(op):
    for mm in re.finditer(r'0x([0-9a-f]{5,8})',op):
        a=int(mm.group(1),16); s=cstr(a)
        if s and len(s)>=4: return f'   ; "{s}"'
    return ''
def dis(va,n=0x100,quiet=False):
    out=[]
    for i in MD.disasm(rd(va,n),va):
        if not quiet: print(f'{i.address:08x}: {i.mnemonic:8s} {i.op_str}{annotate(i.op_str)}')
        out.append(i)
    return out
def xrefs(T,limit=60):
    p=struct.pack('<I',T); hits=[]
    for b,pt,r,v,n in SECS:
        blob=RAW[pt:pt+r]; s=0
        while True:
            j=blob.find(p,s)
            if j<0:break
            hits.append((n,b+j)); s=j+1
    return hits[:limit]
