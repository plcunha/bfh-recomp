#!/usr/bin/env python3
r"""nargs for an MSVC (VC8/VC9) mangled C++ name, from the mangling itself.

Why: the generated import tables (gen/*/impargs.c) get their argument counts
from argcount.py, which reads the ILT and cannot decode a C++ mangled name, so
it guesses -- and the four tables disagree with each other for the same import
(measured: `??4?$basic_string@GU...@PBG@Z` is 2 in renddx9's table and 1 in
swiffplayer's).  win32_call pops 4*nargs after every import, so a wrong count
shifts the caller's frame on every call: the /GS epilogue then restores a
callee-saved register from the wrong slot, which is how ebx became the vbptr of
a local difstream and LoadFont registered its font in .rdata (card t_f09a6e95).

The ABI is fully described by the mangled name, so the count can be derived:

  ?name@Class@@QAEAAV01@PBG@Z
  \__________/ \__/ \_______/
     symbol      |      params
             conv+ret

  - convention: "QAE"/"IAE"/"UAE"/"SAE"/"QBE"/... = __thiscall (callee cleans)
                "@@YA"/"@@CA"/"@@SA"/"@@YG"/"@@CG"  = __cdecl/__stdcall free or
                static function: in THIS codebase the x86 build is /Gd, so a
                free function is __cdecl and the CALL SITE cleans -> 0.
  - the return type is encoded after the convention; a by-value class return
    (`?A...`) makes the caller pass a hidden pointer as the last argument, so
    it counts as one more stack argument.
  - `X` as the whole parameter list means (void).
"""
import sys


class P:
    def __init__(self, s):
        self.s = s
        self.i = 0

    def peek(self, n=1):
        return self.s[self.i:self.i + n]

    def eof(self):
        return self.i >= len(self.s)


def skip_name(p):
    """consume one qualified (possibly template) name component: '?' opens a
    scope and a bare '@' closes it; '@@' is the '::' between components."""
    depth = 0
    while not p.eof():
        c = p.s[p.i]
        if c == '?':
            depth += 1
            p.i += 1
            continue
        if c == '@':
            if p.peek(2) == '@':
                p.i += 2
                continue
            p.i += 1
            if depth:
                depth -= 1
                continue
            return
        p.i += 1


def parse_type(p):
    """consume one top-level type encoding; return 'class' when it is a class
    passed BY VALUE (it then needs the hidden return pointer)."""
    c = p.peek()
    if c in 'PQRSA':                      # pointer / reference
        p.i += 1
        # cv qualifiers on the pointed-to type
        while p.peek() in ('A', 'B', 'C', 'D') and p.peek(2) not in ('B@',):
            if p.peek() in ('A', 'B', 'C', 'D'):
                p.i += 1
                break
        if p.peek() == 'V':               # pointer/reference to class
            p.i += 1
            skip_name(p)
            if p.peek() == '@':
                p.i += 1
        elif p.peek() == '?':             # template class
            skip_template(p)
        else:
            parse_type(p)
        return 'ref'
    if c == '?':                          # template type by value
        cls = skip_template(p)
        return 'class' if cls else 'ref'
    if c == 'V':                          # class by value
        p.i += 1
        skip_name(p)
        if p.peek() == '@':
            p.i += 1
        return 'class'
    if c == '_':                          # _N bool / _J __int64 / _W wchar_t
        p.i += 2
        return 'val'
    if c in 'CDEFGHIJKMNOSTXYZW':
        p.i += 1
        return 'val'
    p.i += 1                              # unknown: consume one, keep going
    return 'val'


def skip_template(p):
    """`?$name@args@` -> consume it; True when the closing `@` ends a class."""
    assert p.peek() == '?'
    p.i += 2                              # "?$"
    while not p.eof():
        c = p.s[p.i]
        if c == '@':
            p.i += 1
            if p.peek() == '@':
                p.i += 2                  # "::" inside a qualified name
            else:
                return True               # end of the template argument list
            continue
        if c in 'PFQRA':
            p.i += 1
            continue
        if c == '?':
            skip_template(p)
            continue
        p.i += 1
    return True


PREFIX = ('QAE', 'QBE', 'QEE', 'IAE', 'IBE', 'IEE', 'UAE', 'UBE', 'UEE',
          'MAE', 'MBE', 'AAE', 'ABE', 'SAE', 'SBE', 'CA', 'SA', 'AA', 'YA',
          'YG', 'CG', 'SG', 'AG', 'EG', 'EA', 'IA', 'QA')


def sep_index(mangled):
    """index of the `@@` that ends the symbol NAME: the first one whose
    suffix is a function-type encoding (a template argument list contains
    `@@` too: `?$char_traits@D@std@@`)."""
    best = -1
    i = mangled.find('@@')
    while i >= 0:
        if any(mangled[i + 2:i + 2 + len(p)] == p for p in PREFIX):
            best = i
            break
        i = mangled.find('@@', i + 1)
    return best


def nargs(mangled):
    i = sep_index(mangled)
    if i < 0:
        return None
    rest = mangled[i + 2:]
    # free / static function: __cdecl in this build -> the call site cleans
    if rest[:2] in ('YA', 'CA', 'SA', 'YG', 'CG', 'SG'):
        return 0
    p = P(rest)
    # convention + storage:  QAE / IAE / UAE / SAE / QBE ...  (3 chars)
    conv = p.peek(3)
    if len(conv) < 3 or conv[2] != 'E':
        return None
    p.i = 3
    hidden = 0
    # return type
    if p.peek(2) == '?A':                 # class returned by value
        p.i += 2
        parse_type(p)
        hidden = 1
    elif p.peek() == '?':
        skip_template(p)
        hidden = 1
    else:
        r = parse_type(p)
        if r == 'class':
            hidden = 1
    n = 0
    if p.peek() == 'X' and p.i + 1 < len(p.s) and p.s[p.i + 1] == 'Z':
        return hidden
    params = p.s[p.i:]
    if '?' in params:                 # nested template in the parameters: the
        return None                   # delimiters are ambiguous, do not guess
    while not p.eof():
        c = p.s[p.i]
        if c == '@':
            p.i += 1
            if p.peek() == 'Z':
                break
            continue
        if c == 'Z':
            break
        parse_type(p)
        n += 1
    return n + hidden


if __name__ == '__main__':
    cases = [
        ("??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ", 0),
        ("??0?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAE@PBG@Z", 1),
        ("??4?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV01@PBG@Z", 1),
        ("??4?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV01@ABV01@@Z", 1),
        ("?append@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@IG@Z", 2),
        ("?substr@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBE?AV12@II@Z", 3),
        ("?find@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIABV12@I@Z", 2),
        ("?find@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIGI@Z", 2),
        ("?clear@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXXZ", 0),
        ("?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z", 0),
        ("?bf_malloc@memory@hfe@dice@@YAPAXIH@Z", 0),
        ("?push_back@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXD@Z", 1),
        ("?erase@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@II@Z", 2),
        ("??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAH@Z", 1),
        ("??0strstreambuf@std@@QAE@PBDH@Z", 2),
        ("?end@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBE?AV?$_String_iterator@GU?$char_traits@G@std@@V?$allocator@G@2@@2@XZ", 1),
        ("?resize@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXI@Z", 1),
        ("?swap@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXAAV12@@Z", 1),
        ("?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@PADH@Z", 2),
    ]
    bad = 0
    for s, want in cases:
        got = nargs(s)
        ok = got == want
        bad += not ok
        print(('ok ' if ok else 'BAD'), got, 'want', want, s[:60])
    print('failures:', bad)
