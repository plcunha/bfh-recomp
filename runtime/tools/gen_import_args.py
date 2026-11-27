#!/usr/bin/env python3
"""Argument-slot count for the C++ imports, read from the CALLEE itself.

`argcount.py` recovers the count from a DLL's ILT; for MSVCP90 (MSVC9 STL, every
method __thiscall) it leaves 0 behind.  A __thiscall whose arguments the callee
must pop, called with nargs = 0, drifts the caller's frame by 4 bytes per call --
the bug class that ate ?swap@, ?allocate@, ?_Tidy@, ?begin@/?end@ and the
wstring copy ctor in this project.  The caller must pop exactly what the callee
does not, so the answer is in the callee's epilogue: `ret N` means it pops N
bytes, `ret` (or a __cdecl signature) means the call site pops everything.

The calling convention is decoded from the mangled name, which is unambiguous:
the third character of the access/cv/call-convention triple is E=__thiscall,
G=__stdcall, A=__cdecl.  Exports of the real msvcp90.dll/msvcr90.dll are then
disassembled (following ILT thunks) and the epilogue must agree with itself; an
inconsistent or missing epilogue yields no entry, and the previous value stays.

    gen_import_args.py --log | --emit msvcp_args.h
"""
import sys

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs

GAME = '/root/bfh-work/poc/game'
DLLS = ['msvcp90.dll', 'msvcr90.dll', 'MemoryDll.dll', 'EasyWeb.dll']
MD = Cs(CS_ARCH_X86, CS_MODE_32)
CC = {'E': 'thiscall', 'G': 'stdcall', 'A': 'cdecl'}

# Virtual FORWARDERS have no epilogue of their own (`mov eax,[ecx] ; jmp
# [eax+SLOT]`), so `epilogue_nargs` sees no `ret` and no row is emitted -- the
# table keeps the previous value.  ?sputn@basic_streambuf is one of these: it
# forwards to ?xsputn@ (msvcp90.dll 0x7519), whose epilogue is `ret 8`
# (0x7595).  A nargs=2 fix for it was measured to stop the caller's frame
# drifting 8 bytes (card t_a57c9794), but with it the front end goes one step
# further in its shutdown and dies at 0x4024c0 (ebp=1, esp=0x10), so it is
# applied by the runtime only under LVLSTACK=1 (msvcp_str.c) and NOT here: the
# no-env baseline has to keep its old behaviour.


def callconv(nm):
    """__thiscall / __stdcall / __cdecl from the mangled name, or None."""
    if not nm.startswith('?'):
        return 'cdecl'                      # plain C name
    if nm.startswith('??_') or nm.startswith('??1') and '@@' not in nm:
        pass
    for i in range(len(nm) - 4, 1, -1):
        if nm[i] in 'QAISU' and nm[i + 1] in 'AB' and nm[i + 2] in 'AEGI':
            return CC.get(nm[i + 2])
    if '@@YA' in nm or '@@SA' in nm:
        return 'cdecl'
    return None


def sig_of(nm):
    """(index, signature) of the mangled signature, or (-1, None)."""
    for i in range(len(nm) - 4, 1, -1):
        if nm[i] in 'QAISU' and nm[i + 1] in 'AB' and nm[i + 2] in 'AEGI':
            return i, nm[i:]
    return -1, None


def void_params(nm):
    """The mangled parameter list is exactly `X` (void): no stack arguments
    except the hidden return pointer of a class returned by value."""
    _, sig = sig_of(nm)
    if not sig or sig[-2:] != 'XZ':
        return None
    return 1 if sig[3:4] == '?' else 0


def resolve(pe, rva):
    """Follow direct jmps and ILT thunks to the real body."""
    for _ in range(8):
        b = pe.get_data(rva, 8)
        if len(b) < 6:
            return rva
        if b[0] == 0xE9:                                        # jmp rel32
            disp = int.from_bytes(b[1:5], 'little', signed=True)
            rva = (rva + 5 + disp) & 0xFFFFFFFF
            continue
        if b[0] == 0xEB:                                        # jmp rel8
            rva = (rva + 2 + int.from_bytes(b[1:2], 'little', signed=True)) & 0xFFFFFFFF
            continue
        if b[0] == 0xFF and b[1] == 0x25:                       # jmp [abs]
            slot = int.from_bytes(b[2:6], 'little')
            va = pe.OPTIONAL_HEADER.ImageBase
            try:
                ptr = pe.get_dword_from_data(pe.get_data(slot - va, 4), 0)
            except Exception:                                   # noqa: BLE001
                return rva
            rva = ptr - va
            continue
        return rva
    return rva


def epilogue_nargs(pe, rva, end=None):
    """The `ret N` of the body, within the function's own extent.

    Every epilogue of one __thiscall pops the same amount, so any `ret N` in the
    body answers it -- but a linear sweep must stop at the function's end or it
    reads the NEXT function's `ret`.  The extent comes from the export table
    (the next exported RVA), which is how the image lays these out.  The value
    used is the most frequent one; a body with only plain `ret`s pops nothing.

    Checked against the counts this project had already derived by hand
    (?swap@ = 1, ?_Tidy = 2, ?substr = 3, ?find = 2, ?allocate = 1,
    ?deallocate = 2, ?begin@/?end@ = 1, the wstring copy ctor = 1)."""
    if end is None or end <= rva or end - rva > 0x4000:
        end = rva + 0x4000
    data = pe.get_data(rva, end - rva)
    counts = {}
    plain = 0
    n = 0
    for ins in MD.disasm(data, rva):
        n += 1
        if n > 4000 or ins.address >= end:
            break
        if ins.mnemonic == 'ret':
            if not ins.op_str:
                plain += 1
                continue
            try:
                k = int(ins.op_str, 16) // 4
            except ValueError:
                continue
            counts[k] = counts.get(k, 0) + 1
    if counts:
        return max(counts.items(), key=lambda kv: (kv[1], kv[0]))[0]
    return 0 if plain else None


def plain_c_epilogue(pe, rva, end=None):
    """The `ret N` of a C-LINKAGE export (`fopen`, `_CxxThrowException`, ...).

    A plain C name carries no calling-convention character, so this generator
    used to assume __cdecl and write 0.  That is right for almost the whole C
    library -- the lifted call site pops its own arguments -- but NOT for the
    few C-linkage exports that are __stdcall: measured, `_CxxThrowException`'s
    body ends with `leave; ret 8`, so every throw leaves 8 bytes on the guest
    stack when the HLE pops nothing, and the caller's epilogue then restores
    ebp/esi/edi from the wrong slots (the "esp virou texto" signature).

    Returns (slots, trustworthy).  A body whose own exit is a plain `ret`
    answers 0; a body with BOTH kinds is only trusted when one non-zero value
    dominates, because a linear sweep can otherwise pick up a neighbouring
    function's `ret N`."""
    if end is None or end <= rva or end - rva > 0x4000:
        end = rva + 0x4000
    data = pe.get_data(rva, end - rva)
    counts = {}
    plain = 0
    n = 0
    for ins in MD.disasm(data, rva):
        n += 1
        if n > 4000 or ins.address >= end:
            break
        if ins.mnemonic == 'ret':
            if not ins.op_str:
                plain += 1
                continue
            try:
                k = int(ins.op_str, 16) // 4
            except ValueError:
                continue
            counts[k] = counts.get(k, 0) + 1
    if not counts:
        return 0, True                     # only plain rets: __cdecl
    k, c = max(counts.items(), key=lambda kv: (kv[1], kv[0]))
    if plain >= c:
        return 0, True                     # the plain exit is the function's own
    if len(counts) > 1 and c < 2:
        return 0, False                    # one stray `ret N`: cannot trust it
    return k, True


def exports(path):
    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
    out = []
    if not hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
        return out, pe
    for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        if e.name and not e.forwarder:
            out.append((e.name.decode('latin1'), e.address))
    return out, pe


def main():
    rows, amb = [], 0
    audit = []
    for d in DLLS:
        try:
            exps, pe = exports('%s/%s' % (GAME, d))
        except Exception as exc:                                # noqa: BLE001
            print('skip', d, exc)
            continue
        starts = sorted({r for _, r in exps})
        def extent(rva):
            for s in starts:
                if s > rva:
                    return s
            return None
        for nm, rva in exps:
            cc = callconv(nm)
            if cc is None:
                amb += 1
                continue
            if cc == 'cdecl':
                if not nm.startswith('?') and d == 'msvcr90.dll':
                    # C-linkage export: do not ASSUME __cdecl, MEASURE the
                    # epilogue.  `_CxxThrowException` is __stdcall (`ret 8`).
                    # Only a .text export can be measured -- data exports
                    # (_pwctype, _mbcasemap, ...) are tables whose bytes decode
                    # as nonsense "code" with a stray `ret N` in it.
                    sec = pe.get_section_by_rva(rva)
                    if sec is not None and sec.Name.rstrip(b'\0') == b'.text':
                        body = resolve(pe, rva)
                        k2, ok2 = plain_c_epilogue(pe, body, extent(rva) if body == rva else extent(body))
                        if not ok2:
                            amb += 1
                        if 0 < k2 <= 20:      # >20 slots is a table, not a call
                            audit.append((d, nm, k2))
                            rows.append((d, nm, k2))
                            continue
                rows.append((d, nm, 0))
                continue
            vp = void_params(nm)
            if vp is not None:
                rows.append((d, nm, vp))
                continue
            if nm in VIRTUAL_FORWARD:
                rows.append((d, nm, VIRTUAL_FORWARD[nm]))
                continue
            body = resolve(pe, rva)
            k = epilogue_nargs(pe, body, extent(rva) if body == rva else extent(body))
            if k is None:
                amb += 1
                continue
            rows.append((d, nm, k))
    if '--log' in sys.argv:
        for d, nm, k in rows:
            print('%-3d %-14s %s' % (k, d, nm))
        print('# ambiguous/unknown: %d' % amb)
        return
    if '--audit-c' in sys.argv:
        for d, nm, k in audit:
            print('%-3d %s' % (k, nm))
        print('# %d C-linkage exports pop arguments, %d ambiguous' % (len(audit), amb))
        return
    out = sys.argv[sys.argv.index('--emit') + 1]
    with open(out, 'w') as f:
        f.write('/* GENERATED by tools/gen_import_args.py -- do not edit.\n'
                ' * Argument slots for every import whose calling convention makes the\n'
                ' * CALLEE pop: __thiscall/__stdcall -> the epilogue\'s `ret N` (N/4), read\n'
                ' * from the real msvcp90.dll/msvcr90.dll; __cdecl -> 0, because the lifted\n'
                ' * call site pops those itself.  Data exports (npos, cout, vtables) and the\n'
                ' * ones whose epilogue could not be read unambiguously are absent and keep\n'
                ' * the generated table\'s value.  Consumed by win32_init(). */\n')
        f.write('typedef struct { const char *name; unsigned char nargs; } MsArgs;\n')
        f.write('static const MsArgs g_msargs[] = {\n')
        for d, nm, k in rows:
            f.write('  { "%s", %d },\n' % (nm.replace('\\', '\\\\').replace('"', '\\"'), k))
        f.write('};\n#define G_MSARGS_N (sizeof g_msargs / sizeof *g_msargs)\n')
    print('wrote', out, len(rows), 'entries,', amb, 'ambiguous')


if __name__ == '__main__':
    main()
