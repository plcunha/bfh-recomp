#!/usr/bin/env python3
"""Measure `ret N` of MSVCP90 exports (ground truth for the nargs table).

The runtime pops 4*nargs after every import.  For a __thiscall method the
callee pops `this`'s stack arguments itself (`ret N`), so N/4 is the only
correct value; a table entry (or a mangling-derived count) that disagrees
drifts the caller's frame 4 bytes per call and the /GS epilogue then restores
esi/edi/ebx from the wrong slots -- the bug family measured in R180 (the
manipulator overload) and in R199 (`??6?$basic_ostream@...@H@Z`).

usage: msvcp_ret.py [name ...]        (no args = the imports this card cares about)
"""
import re
import sys

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs

DLL = '/root/bfh-work/poc/game/msvcp90.dll'
MD = Cs(CS_ARCH_X86, CS_MODE_32)

WANT = [
    '??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@H@Z',
    '??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@I@Z',
    '??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@N@Z',
    '??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@PBD@Z',
    '??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@P6AAAVios_base@1@AAV21@@Z@Z',
    '?begin@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$_String_const_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ',
    '?end@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$_String_const_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ',
    '?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QAEHD@Z',
    '?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QAEXH_N@Z',
    '?str@?$basic_ostringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ',
    '??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ',
]


def main():
    pe = pefile.PE(DLL, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
    exp = {}
    for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        if e.name:
            exp[e.name.decode()] = e.address
    img = pe.get_memory_mapped_image()
    want = sys.argv[1:] or WANT
    for nm in want:
        rva = exp.get(nm)
        if rva is None:
            print("%-8s <no export> %s" % ("?", nm[:80]))
            continue
        code = img[rva:rva + 0x300]
        rets, fwd = [], None
        for ins in MD.disasm(code, rva):
            if ins.mnemonic == 'ret':
                rets.append(ins.op_str or '0')
                if len(rets) >= 3:
                    break
            if ins.mnemonic in ('jmp', 'call') and ins.op_str.startswith('0x'):
                tgt = int(ins.op_str, 16)
                sub = img[tgt:tgt + 0x300]
                # a virtual forwarder: mov eax,[ecx]; jmp [eax+N]
                if re.match(r'^ret', '') or True:
                    for i2 in MD.disasm(sub, tgt):
                        if i2.mnemonic == 'ret':
                            fwd = (hex(tgt), i2.op_str or '0')
                            break
                    break
        print("%-8s rva=0x%06x rets=%s fwd=%s  %s" %
              (rets[0] if rets else ("fwd:" + str(fwd) if fwd else "?"),
               rva, rets, fwd, nm[:78]))


if __name__ == '__main__':
    main()
