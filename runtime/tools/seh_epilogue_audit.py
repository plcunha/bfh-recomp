#!/usr/bin/env python3
"""Audit the lifted functions that END in the shared SEH epilogue 0x8adfff.

WHY.  The card t_47cfc895 inherited the claim "15 792 lifted functions end at
0x8adfff and 15 477 have no push ebx/esi/edi, so they destroy the caller's
callee-saved registers".  That claim is a *false positive class*: MSVC /GS+SEH
establishes the frame with a CALL to `__EH_prolog3` (0x8adf27), which itself
pushes ebx/esi/edi and installs the (cookie-encoded) frame pointer -- so the
pushes are not in the caller's body.  This tool separates the real cases.

WHAT IT CLASSIFIES.  For every `void sub_XXXXXXXX(CPU *restrict c)` body in
gen/all2/shard_*.c:

  epi_tail   the body's last call is `sub_008adfff(c)` (the shared epilogue)
  frame      the body establishes its own frame, i.e. within the first 10
             statements it either
               * calls an EH prolog (0x8adf27 / 0x8adf5a / 0x8adfc6), or
               * does `PUSH32(c->ebp); c->ebp = esp;` and pushes at least one
                 of ebx/esi/edi right after it (classic non-SEH prologue)
  BAD        epi_tail and NOT frame  -> a candidate for the bug class
             (the pops of the shared epilogue then read the CALLER's stack)

usage: seh_epilogue_audit.py [-v] [--list N] [addr ...]
       (with addresses it prints the classifier's verdict for each)
"""
import os
import re
import sys

GEN = "/root/bfh-work/nfsu2-web-src/gen/all2"
HDR = re.compile(r"^void (sub_([0-9a-f]{8}))\(CPU \*restrict c\) \{", re.M)
EPI = "sub_008adfff(c)"
PROLOGS = ("sub_008adf27(c)", "sub_008adf5a(c)", "sub_008adfc6(c)")
CALLEE_SAVED = ("PUSH32(c->ebx)", "PUSH32(c->esi)", "PUSH32(c->edi)")


def bodies():
    for fn in sorted(os.listdir(GEN)):
        if not (fn.startswith("shard_") and fn.endswith(".c")):
            continue
        txt = open(os.path.join(GEN, fn), errors="replace").read()
        ms = list(HDR.finditer(txt))
        for i, m in enumerate(ms):
            end = ms[i + 1].start() if i + 1 < len(ms) else len(txt)
            yield m.group(1), int(m.group(2), 16), txt[m.end():end]


def classify(body):
    """Return (epi_tail, frame, prologue_kind)."""
    stmts = [s.strip() for s in body.split(";") if s.strip()]
    # o corpo termina com `... ; POP32(c->eip); return; }` e o trecho seguinte
    # traz o comentario da proxima funcao: descarta esse rabicho antes de olhar
    # para as ULTIMAS instrucoes.
    while stmts and ("/* =====" in stmts[-1] or stmts[-1] in ("}", "};")
                     or stmts[-1].startswith("}\n")):
        stmts.pop()
    tail = stmts[-4:] if len(stmts) >= 4 else stmts
    epi_tail = any(EPI in s for s in tail)
    head = " ".join(stmts[:10])
    kind = ""
    for p in PROLOGS:
        if p in head:
            kind = "eh:" + p.split("(")[0]
            break
    if not kind:
        if "PUSH32(c->ebp)" in head and "c->ebp = (uint32_t)(c->esp)" in head:
            after = head.split("c->ebp = (uint32_t)(c->esp)", 1)[1][:300]
            if any(c in after for c in CALLEE_SAVED):
                kind = "push:ebp+cs"
    if not kind and any(c in head for c in CALLEE_SAVED):
        kind = "push:cs-only"
    return epi_tail, bool(kind), kind


def main():
    argv = sys.argv[1:]
    verbose = "-v" in argv
    limit = 20
    if "--list" in argv:
        limit = int(argv[argv.index("--list") + 1])
        del argv[argv.index("--list"):argv.index("--list") + 2]
    want = {int(a, 16) for a in argv if not a.startswith("-")}

    n_fn = n_epi = n_bad = 0
    bad = []
    verdict = {}
    for name, addr, body in bodies():
        epi_tail, frame, kind = classify(body)
        n_fn += 1
        if epi_tail:
            n_epi += 1
            if not frame:
                n_bad += 1
                bad.append((addr, name, kind))
        if addr in want:
            verdict[addr] = (epi_tail, frame, kind, len(body))

    print("functions lifted          : %d" % n_fn)
    print("end in the SEH epilogue   : %d" % n_epi)
    print("  ... WITH own frame      : %d" % (n_epi - n_bad))
    print("  ... WITHOUT own frame   : %d   <- cadeiras para a classe de bug" % n_bad)
    if bad:
        print("\nfirst %d of the %d candidates (no frame, ends in sub_008adfff):" % (min(limit, n_bad), n_bad))
        for addr, name, kind in bad[:limit]:
            print("  0x%08x %s" % (addr, name))
    for a in sorted(verdict):
        e, f, k, ln = verdict[a]
        print("\n0x%08x %s: epi_tail=%s frame=%s (%s) body=%d chars"
              % (a, "sub_%08x" % a, e, f, k or "-", ln))
    if verbose:
        print()


if __name__ == "__main__":
    main()
