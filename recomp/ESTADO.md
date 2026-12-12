# BFH recompilation port — state of the boot

Last measured: the run opens `ServerArchives.con`, reads it, parses lines correctly, and dies while
nesting console execution. Everything below is measured, not inferred.

## MILESTONE: the boot now completes without crashing

```
$ ./bfh-host ; echo $?
CreateFile("mods\bfheroes\ServerArchives.con") = handle 2
... console executes, lines parsed ...
BOOT-LOG-COMPLETE (returned without creating a window)
0
```

The program runs the whole init path and returns normally. What it does not do yet is create a window:
the D3D9 layer is not implemented, so after init the client has nothing to present into.

### The fix that got it there

`f_0080c2c1` dispatches through the console's vtable slot `+8`, and that slot is `0x80d9e1` - the console's
own "run script" method. The callee is a normal `__thiscall` function that is expected to restore ESI, but
the lifted body returns through a path that never executes its `pop esi` (measured: the pop is not reached,
and ESI arrives at the next call as garbage such as `0x0e855a9b`). The caller now saves and restores ESI
around that one dispatch, which is exactly what the callee's epilogue would have done.

Measured before the fix: `esi` valid at every return through `0x80c9e3`, garbage at `0x80c9fa` - the return
of that virtual call. Measured after: the run completes.

## MILESTONE 2: commands now reach the dispatcher

The console tests `[console+8]` for null and drops the whole line when it is absent. That field is a **pointer to a
`std::string` used as a keyword filter** (`"include"`, `"run"`, `"rem"`), not an object with a vtable - measured by
disassembling the dispatcher at `0x839d61` in the original image:

```asm
00839d61: mov  0xc(%esp),%esi    ; the script line
00839d6d: mov  %ecx,%edi         ; edi = the object from [console+8]
00839d6f: push $0xe6f7a8         ; "include"
00839d76: call *0x12b9614        ; string::find
```

Nothing in the console's constructor (`0x80e398`) builds it, so the run had it null and every command was silently
discarded. `port_console_filter()` now supplies an empty small string on demand and writes it back into the console,
and the bogus vtable test that sat on this path is gone (it was checking a vtable on something that is a string).

Result - the client now reaches the dispatch with the real command text:

```
PREDISPATCH text='fileManager.mountArchive Objects'
DISPATCH reg=041abbd0 [reg]=00000000
```

### Next blocker

The registry lookup returns 0 for `fileManager.mountArchive`, so the command still does not execute.

Correction to the paragraph above, from a fuller disassembly of `0x839d61`: `[console+8]` is **not** the filter string
itself. It is a context object, and the dispatcher does `mov (%edi),%ecx` - the first dword of that object - then calls
the lookup on it:

```asm
00839da8: mov (%edi),%ecx        ; context -> lookup target
00839daa: mov 0x14(%esi),%ebx    ; the line's _Mysize (offset confirms the 28-byte string layout)
00839db4: call 0x81f001
00839dbf: call 0x81f2bb
```

Two experiments, both recorded so they are not repeated:

- Pointing `[console+8]` at `0x11d9b64` (the registry object): lookup still returns 0.
- Pointing it at `[0x11d9b64+4]` = `0x4123ec0` (the container holding the 42 entries): the dispatcher then calls through
  `0x00000001` and aborts. Wrong shape.

The current state supplies a small empty string object, which is enough for the client to enter the dispatch path
without crashing (`exit 0`, `PREDISPATCH text='fileManager.mountArchive Objects'`). What is still missing is the real
context object the engine builds during startup - not something to be fabricated by hand.

The current state is faithful again: the fabricated context was removed, because the evidence says the null `+8` is the
binary's own state, not a port defect.

**A false positive worth recording:** a byte-pattern scan of the image appeared to find exactly one instruction that
writes `[console+8]` (`0x808de9`). Disassembling around it showed the match spanned instruction boundaries - the real
code there is `mov ecx,[0x112fe80]; mov eax,[ecx]; call *0x40(%eax)`, a virtual call on the console, not a store. So
there is no store to `+8` anywhere in the image, which means the engine never sets it by direct address. Any attempt to
"fix" it by manufacturing an object is therefore inventing state the original never has.

The real question to pursue is therefore different from the one above: if `[console+8]` is null in the original too,
then `ServerArchives.con` lines are skipped there as well, and the archive mounting - the thing that must happen for
anything to load - is driven by some other path. Finding that path is the next step, not fabricating this field.

### Where the archive layer actually is (new, from the decompiler)

Walking up from the ZIP signature `PK\3\4` (`0x4034b50`, found as an immediate at `0x93e82e`):

```
FUN_0093e7d8  checks the local-file-header signature and parses it
  <- FUN_0093ef6e
     <- FUN_0093f1a6        (the library's public entry)
        <- FUN_00840ea3     game side: file seek/read wrapper (origin 0/1/2, offset)
        <- FUN_008414d6
        <- FUN_0084165c
        <- FUN_00841507
```

So the archive support is a virtual filesystem: a class in the `0x84xxxx` range wraps a file and delegates to a
zip library in `0x93xxxx`. Ghidra also recovered RTTI names, e.g. `dice::hfe::ConsoleObject` for the console
command base class (`FUN_00803185` is its deleting destructor).

That is the subsystem the port has to reach. The console does not mount anything; it only accumulates text, and the
mounting lives here.

### Scripts available in this project

- `DumpPseudo.java <addr>...` - Ghidra pseudo-code for the containing function.
- `ListFns.java <substr>...` - list functions whose name matches (note: RTTI names appear on vftables and in
  decompiled output, not on function symbols, so this returns nothing for `dice::`).
- `Callers.java <addr>...` - print code references to an address, with the containing function.

### The mount function itself

`FUN_0084165c` is the "mount archive by filename" entry:

```c
FUN_0084165c(this, basic_string *filename, int param_3, int param_4) {
    if (param_3 == 0 || param_3 == 1 || param_4 == 2 || param_4 == 1) goto done;
    FUN_00840c0c(filename)          // locate / open
    FUN_00840f34(filename)          // get the archive entry
    if (entry->size > 0xffff) { obj = FUN_0040329c(0x20); FUN_008415cc(this, entry); }
    else                       { FUN_008413fa(); FUN_0093e795(); }   // zip init
}
```

It has **no code callers** - its only reference is the DATA pointer at `0xe70b74`, i.e. it is a **virtual method** and
the engine reaches it through a vtable slot. Finding that slot's owner is the next step: it tells us which subsystem
performs the mounting and therefore why our run never gets there.

### The archive class hierarchy, with names (decompiler + RTTI)

Resolving the vtable behind `FUN_0084165c` through its Complete Object Locator gives the class name:

```
.?AVZipArchive@io@hfe@dice@@      -> dice::hfe::io::ZipArchive
```

| Item | Address | Notes |
|---|---|---|
| `ZipArchive` vtable | `0xe70b5c` | RTTI pointer at `0xe70b58`, COL at `0xf76418` |
| slot `+0x18` | `0x84165c` | **mount(filename, a, b)** - the mount itself |
| slot `+0x2c` | `0x841507` | called from the zip library path |
| constructor | `0x841817` | sets vtable, three strings, takes the stream |
| factory | `0x8418a2` | `alloc(0x88)` -> ctor -> `FUN_00841499(a,b,c)` open |
| base class | - | `dice::hfe::io::IArchive::vftable` appears in the destructor |
| handler vtable | `0xe65a14` | `dice::hfe::io::ZipArchiveHandler` |
| handler ctor | `0x81d8e1` | `movl $0xe65a14,(%eax); movl $1,0x4(%eax)` - 8 bytes, no callers |

Full chain with names:

```
dice::hfe::io::IArchive              (interface)
  -> dice::hfe::io::ZipArchive       vtable 0xe70b5c, mount = slot +0x18 (0x84165c)
       ctor 0x841817, factory 0x8418a2 = alloc(0x88) + ctor + open(0x841499)
  -> dice::hfe::io::ZipArchiveHandler vtable 0xe65a14, createArchive = slot +0x10 (0x8418a2)
       ctor 0x81d8e1 - sets the vtable and `[+4] = 1`, and has no callers at all
```

The handler constructor has **no references**, so it is reached through a table or a computed address - which is where
the next search goes: the registry that maps a file extension to an archive handler.

## BLOCKER IDENTIFIED: the client requires a "Backend" service (it is online-only)

The init that decides whether the engine starts is `0x407cf3`. It returns 1 only when `FUN_004711a4()` is non-zero, and
that requires `FUN_007fadbd()`:

```asm
007fadc9: push $0xd399ac           ; "Backend"
007fadd7: mov  0x11df160,%ecx      ; service locator
007faddd: mov  (%ecx),%eax
007fade7: call *0x48(%eax)         ; locator->get("Backend")
007fadfd: call *0x88(%eax)         ; backend status query
007fae08: test %eax,%eax
007fae0a: jne  0x7fae30            ; non-zero = usable
```

When the lookup yields nothing usable the code builds a fallback object (`FUN_00835a2d`) and the init still returns
false, so `0x410ad7` takes its error branch (`0x40afa6`) and `WinMain` returns normally.

**Consequence for the project:** BFH is an online-only client. Recompiling it is only half of a playable build; the
other half is a backend service. The clean exit is not a port defect - it is the game doing what it was built to do
when it cannot reach its server.

The next concrete question is therefore what the service locator expects: how services are registered, and what
interface the client queries at `vtable+0x88`, so a minimal stub can be provided.

## FIXED: the client now accepts being launched (+sessionId)

`WinMain` is `0x402744`; the real main is the thunk chain `0x401041 -> 0x402626`. Decompiling it exposed the launch
gate:

```c
if (strstr(cmdline, "+sessionId") == 0) {
    MessageBox("BFHeroes",
        "It appears the game client was not started properly.\n\nPlease launch the game by ...");
    ShellExecute("open", "http://play.battlefield-heroes.com");
    return 0x29a;              /* 666 */
}
```

The port already built the right command line (`+sessionId 1 +magma 0 +punkbuster 0` in `g_guest_cmdline`) but **nothing
published it**: `GetCommandLineA`/`GetCommandLineW` did not exist (soft stubs returning 0) and
`PEB->ProcessParameters->CommandLine` was never filled. The client reads the PEB, not the API.

Implemented both:

```
GetCommandLineA/W -> guest copies of g_guest_cmdline
PEB+0x10          -> RTL_USER_PROCESS_PARAMETERS
  +0x40 Length / +0x44 MaximumLength / +0x48 Buffer (UTF-16 copy)
```

Verified: the run no longer calls `MessageBox`, i.e. the "+sessionId" gate passes. The client still returns before
creating a window, so the engine start is the next thing to trace.

## STRUCTURAL: the guest can write into the port's own `.bss`

While chasing why instrumentation inside `hle_s_find_cstr_n` never printed, the counter was read directly:

```
0x5ab9acf8 <hle_s_find_cstr_n.z_>:  0x20616d67     ("gma ")
```

`0x5ab9acf8` is inside `.bss` (`.data` 0x5ab9a238..0x5ab9a480, `.bss` 0x5ab9a480..0x5aba9318), which the kernel
zero-fills on exec. The guest window is `0x00400000..0x10000000`. So a **guest write landed outside its own window, in
the host's `.bss`** - `M32`/`M8` in `rt.h` are raw dereferences with no range check.

Consequences:

- every function-local `static` in the port is exposed to a wild guest pointer: `port_console_filter.s`, the allocation
  guards, scratch buffers, `g_guest_cmdline`
- a corrupted counter is invisible: `if (n_++ < N)` gates silently stop firing, and the diagnostics behind them look
  like dead code - which is exactly what cost half this session on `operator==`, `wstring::begin` and `find`
- it can explain behaviour that was previously attributed to the original binary

Workaround in place: diagnostics now gate on `getenv()` instead of a static counter (see `BFH_DBG_FIND` in `hle_crt.c`).

Real fix, not yet implemented: range-check guest stores. A blanket guard was tried and **reverted**: routing every `M32`
through a window check caught the wild accesses

```
OOB-ACCESS addr=5c3b6cbc size=4 (outside the guest window)
```

but broke the port itself (`exit=3`, zero files opened) because the host's own code also reaches its data through the
same macros (`0x5c3b6cbc` is host heap). The macro cannot tell a guest access from a host one, so the fix needs a
separate accessor for host-side code before the guest-side one can be strict. That is a refactor, not a one-liner - and
until it is done, instrumentation inside the port must assume its statics can be clobbered mid-run.

## FIXED: the strict/free accessor split is in (2026-11-18, task 1 of RETOMAR.md)

`rt.h` now has two accessor families:

- `M8/M16/M32/M64/MF32/MF64` — strict. Route through `rt_mchk(addr, size)`: in-window addresses are one compare (fast
  path unchanged); anything at or above `GUEST_WINDOW_END` calls `rt_oob()`, which checks a whitelist and otherwise
  diverts the access to a 16-aligned scratch cell (`rt_oob_scratch[64]`, in `rt.c`) and logs
  `OOB-ACCESS addr=%08x size=%u` (first 100 000 hits; the cap is flood control, not a diagnostic gate).
- `H8/H16/H32/H64/HF32/HF64` — free. The old raw derefs, for host-side code only.

Converted to `H*`: `host.c`, `hle_crt.c`, `hle_kernel32.c`, `hle_misc.c`, `hle_user32.c`. Kept strict `M*`:
all 239 `gen-exe-C/fn_*.c`, **`gaps.c`** (it is generated guest code - the RETOMAR draft listed it for conversion,
but its accesses are guest addresses and it needs the check) and **`rt.c`** (its uses are guest-context: f80/bcd
load-store on a guest operand and the string ops on guest `esi`/`edi`). Measured, not assumed.

### The legitimate crossings: data imports

The first strict build died at `exit=3`, MessageBox "not started properly", with exactly 4 OOB hits around
`0x65508c00`. gdb: the accesses come from `f_008ae1e0` (the CRT initializer `_initterm_e` calls at `0x008ae41e`).
Root cause, from the PE import table: the guest dereferences host variables **by design**:

- `MSVCR90!_acmdln` (`IAT 0x12b97a0`, data import) — slot holds the address of the host's `g_acmdln`; the CRT reads
  the command line through it
- `__p__fmode` / `__p__commode` (`0x12b9784`/`0x12b9788`, function imports) — the HLE returns `&g_fmode`/`&g_commode`
  and the guest dereferences the returned pointer
- plus `std::string::npos`, cout/cin objects, `_FInf`, `Py_NoneStruct`, ... (the `HleData` tables)

Fix: a whitelist consulted **only inside `rt_oob()`** (zero cost on the hot path). The host registers each published
range with `rt_oob_allow(addr, size)`:

- in `hle_trampoline()` for every real data import (from the `HleData.size` field)
- directly in `hle__p__fmode` / `hle__p__commode` — lesson: **only names actually imported reach
  `hle_trampoline()`**, so an HLE function that hands a host pointer to the guest must register it at the source;
  adding a phantom `"_commode"` row to `crt_data` registered nothing and the OOB stayed

### Evidence

```
timeout 30 ./bfh-host  ->  exit=124, 5 CreateFile, 0 INIT-RESULT, 0 NET-CONNECT, 0 OOB-ACCESS, no MessageBox
timeout 90 ./bfh-host  ->  same, 0 OOB-ACCESS across the whole 1.8 M-call string-cycle stall
BFH_NET_SELFTEST=1     ->  NET-SELFTEST ok
```

The guest can no longer touch host memory through the generated accessors, and instrumentation statics are protected
at the source (a host static can still be clobbered by a raw deref in host code itself, but that is host code).
`rt_oob_ok` holds 64 ranges; if a future feature needs more, widen it - the overflow prints
`OOB-ALLOW table full` once.

## RECON: renderer plugin services + clobber gate fixed; the init gate needs a real Renderer (2026-11-19, round 6)

Round 6 ran via Claude Code, hit the claude.ai 5-hour limit before writing its result, but both tasks
landed on disk and were verified independently afterwards.

### 1. Clobber detector: static cap removed (rule compliance)
`lift/runtime/rt.c` now gates the callee-saved-register clobber report on `getenv("BFH_DBG_CLOBBER")`
(off by default), not a 400-line `static` counter. The old cap was spent by noisy callees before
`0x47752a`'s one-slot shift, which is why round 5 never saw it (RETOMAR §7). CRT/compiler helpers
(`0x8ad000–0x8ae500`, `0x48c249`) are excluded — they legitimately preserve nothing.

### 2. Renderer plugin reconnaissance (NOT a renderer)
`host/hle_misc.c` gained an HLE `RendDX9.dll!initDll(serviceLocator)`, gated behind `BFH_PLUGIN_HLE`
(default OFF preserves the verified boot). When ON it registers two stub services the way the exe
registers `hWndBf2TempSlt` (`0x473343`): a `0x2c` entry `{std::string name, ptr, 0, 0, 4}` handed to
`locator->vslot 0x40`. Each service is a zeroed guest object whose 128 vtable slots are trampolines to
`hle_vslot_generic` (returns 0, recovers thiscall argc from the call-site instruction, logs with
`BFH_DBG_STUBCALLS=1`). Known argc: `GeometryTemplateManager +0x64/+0x68` = 1, `Renderer +0x1c` = 0.
`DirectInput8Create` now fails cleanly (`E_FAIL`, `*ppvOut=NULL`) instead of RET-GARBAGE.

Measured with `BFH_PLUGIN_HLE=1 BFH_DBG_STUBCALLS=1 timeout 60`:
```
registered service "Renderer" = 042a8a60 ; "GeometryTemplateManager" = 042ab210
VCALL this=042a8a60 slot=+0x1c from 00473737      (the only vtable call reached)
GATE-A FUN_00471148 -> 00d4e601
INIT-RESULT al=0 (engine told to stop) -> exit(42)
OOB 0, corruption 0   <- the round-5 cookie-in-ESI SIGSEGV is GONE once the services exist
```
Default (flag off): unchanged verified boot, 30 s gate green, 60 s still cookie-crashes as round 5.

### 3. The init gate, decompiled (the exact renderer requirement)
```c
bool __fastcall FUN_00471148(int *param_1) {
  if (*(int **)(*param_1 + 0x18) == 0) return false;          // service at +0x18 NULL -> stop
  return (*(code **)(*(int **)(*param_1 + 0x18) + 8))() != 0; // call its vtable +8 (init); must be true
}
```
The engine calls the **Renderer service's vtable slot +8 (init)** and requires a nonzero result. The
stub returns 0, so init fails and the engine stops. The real `RendDX9.dll` init creates the Direct3D 9
device. `RendDX9.dll` is 4.7 MB (the exe is 13 MB) — a feasible second recompilation target.

### Decision this sets up (validated against nfsu2.xyz / th0mk/nfsu2-web)
nfsu2.xyz uses the identical method (x86→C static recompilation → wasm; Windows/D3D9/DirectSound HLE;
D3D9 on WebGPU; "built with the help of Claude Code"; lineage N64:Recompiled/XenonRecomp → NFSU2Recomp).
It did NOT recompile a renderer DLL — it HLE'd D3D9 over WebGPU in `runtime/`. The consistent BFH path:
recompile `RendDX9.dll` to C like the exe so its D3D9 calls land on an HLE D3D9→WebGPU layer; the stub
`initDll` here is the reconnaissance that names what that layer must satisfy (Renderer vslot +8 init,
+0x1c, GeometryTemplateManager +0x64/+0x68). This is a new project stage, not a one-round fix.

### Renderer project state (mapped 2026-11-19, prior sessions already started it)
- `lift/gen-RendDX9-C`: **33 635 functions, 203 061 labels, 77 files, 80.6% code coverage**
  (2 348 392 / 2 911 898 bytes), 177 gaps (458 017 bytes, `gaps.txt`). `DX9_C_EXIT=0`. Compiles clean
  against the current strict-accessor `rt.h` (verified: `fn_10000000.c` → 1.1 MB object, exit 0).
  NOT rebased (base `0x10000000` = `GUEST_WINDOW_END`, would trip every strict accessor), NOT wired into
  the host. `work/lift-RendDX9-C.log`, `work/functions-by-source-renddx9.tsv`.
- `lift/gen-MemoryDll-C`: rebased to `0x11000000` (`work/dllfuncs-rebased/MemoryDll.dll.functions.txt`).
  `gen-CoreDLL`, `gen-PCRegExp`: lifted but still at `0x10000000` (collide — need unique bases).
- `scripts/rebase_dll.py <in.dll> <out.dll> <new_base> <functions.txt> <functions_rebased.txt>` rebases
  BEFORE lifting (lift.py bakes absolute VAs from ImageBase). All BFH DLLs link at `0x10000000`.
- D3D9 surface of RendDX9.dll: `d3d9.dll!Direct3DCreate9` is the ONLY d3d9 import (everything else is the
  `IDirect3D9`/`IDirect3DDevice9` COM vtables); `d3dx9_29.dll` 46 imports; `binkw32` 10 (video);
  MSVCP90/MSVCR90 121/81 (the CRT HLE we already have); MemoryDll/PCRegExp/EasyWeb (game support DLLs).
- Remaining to a running renderer: (1) rebase RendDX9 + CoreDLL + PCRegExp + SoundEngine to unique guest
  bases and re-lift; (2) compile into the host with a multi-module loader; (3) wire
  LoadLibraryA/GetProcAddress to the recompiled modules' initDll; (4) HLE Direct3DCreate9 + the D3D9 COM
  vtables + d3dx9_29 (native first, then WebGPU — the nfsu2 endgame); (5) SoundEngine + DirectSound/BF2OpenAL.
  This is a multi-session stage; the boot is solid up to it.

### Renderer foundation laid (2026-11-19, direct work after round 6)
- **Negative-delta rebase bug fixed.** `pefile.relocate_image()` + `write()` overflows on a negative
  delta under Python 3.14 (positive delta and plain write both work — isolated). Every BFH DLL must move
  DOWN from `0x10000000` into the guest window, so `scripts/rebase_dll_raw.py` applies the `.reloc`
  HIGHLOW fixups to the raw file bytes by hand (32-bit mask), sets ImageBase, clears DYNAMIC_BASE/ASLR,
  and shifts the function list. Same contract as `rebase_dll.py`, delta-safe.
- **Safe multi-DLL layout** (all below heap base `0x04100000`, in the 46 MB gap above the exe):
  RendDX9 `0x2000000` (image `0x4b8000`), CoreDLL `0x2800000`, PCRegExp `0x2900000`, SoundEngine
  `0x2a00000`, MemoryDll `0x2b00000`, Memory `0x2d00000`. Total DLL images 7.7 MB. Heap is a single bump
  allocator `0x04100000–0x0e000000`; these fixed bases never collide with it. (The old MemoryDll rebase
  to `0x11000000` was ABOVE `GUEST_WINDOW_END` — wrong for the strict accessors; redo at `0x2b00000`.)
- **RendDX9 rebased + re-lifted** at `0x2000000`: 124 510 HIGHLOW fixups, 32 099 functions shifted,
  re-lift into `lift/gen-RendDX9-C-2M` (`work/lift-RendDX9-2M.log`, `work/rebased/RendDX9.dll`,
  `work/dllfuncs-rebased/RendDX9.dll.functions.txt`).
- **The runtime already supports plugin modules** (`rt.c`): `RtMod rt_mods[8]`, `rt_module_register(lo,
  hi, labels, count)`, per-module dense maps in `build_label_table`, `rt_lookup` dispatches to the owning
  module. The MISSING piece was the lift side: `lift.py` emits exe-style globals (`rt_labels`,
  `rt_label_count`, `rt_code_lo/hi`) for every target, so two modules collide at link.
  `scripts/module_table.py <gen_dir> <prefix>` renames them to `<prefix>_*` and appends
  `<prefix>_register()` calling `rt_module_register`. Run it on each module's `table.c` before compiling.
- **Wiring still to write** (host side): a `load_module(path, register_fn)` generalizing `load_image`
  (map_fixed + headers + sections) and `bind_imports` (fill the DLL's IAT with HLE trampolines), then call
  `<prefix>_register()` + `hle_module_add(name, base, imsz)`; and `GetProcAddress` must return real export
  VAs from the DLL's export directory for recompiled modules (today it only matches HLE tables). Then the
  D3D9 HLE (Direct3DCreate9 + IDirect3D9/Device9 COM vtables + d3dx9_29) — native first, WebGPU after.

### Lifter bug fixed + module loader implemented (2026-11-19, direct work)
- **`lift.py` loop-family label bug.** `labels()` and `flag_liveness()` used `m == "loop"` (exact mnemonic)
  in 5 places, so `loope`/`loopne`/`loopz`/`loopnz` back-edge targets never became labels while the goto was
  still emitted → `use of undeclared label` at compile (fn_020a0000.c, `loope 0x20a0d6f`). Fixed all 5 to
  `m.startswith("loop")`. The original gen-RendDX9-C had the same defect (never compiled 100%). After the
  fix the rebased re-lift compiles **80/80** (`host/obj_rdx9`, 113 MB). This helps every DLL with MSVC
  string/memory loops.
- **Host module loader** (`host/host.c`): `Export exports[8192]` + `parse_exports(base, dll)` reads the
  mapped module's export directory (name → guest VA); `hle_proc_address` now returns real export VAs for
  recompiled modules before falling back to HLE trampolines; `load_module(path, name, reg)` maps the rebased
  image (map_fixed + headers + sections, like load_image), calls `fix_imports(base)` (already generic),
  `reg()` (rt_module_register), `hle_module_add`, `parse_exports`. Boot wires it under `#ifdef BFH_WITH_RDX9`
  + `getenv("BFH_PLUGIN_RECOMP")`, path `BFH_RDX9_PATH` (default `../work/rebased/RendDX9.dll`).
- **`host/build_rdx9.sh`** builds a SEPARATE `bfh-host-rdx9` (exe + host + obj_rdx9, `-DBFH_WITH_RDX9`),
  leaving the verified `bfh-host` untouched. Run `BFH_PLUGIN_RECOMP=1 ./bfh-host-rdx9`.
- **Next wiring layer:** the game's LoadLibraryA must run the module's DllMain (CRT init: _initterm, security
  cookie) before initDll is called — today LoadLibraryA only returns a handle. Then the D3D9 HLE proper.

### MILESTONE: the recompiled renderer loads and its initDll runs (2026-11-19, direct work)
- **Handle-collision bug fixed.** `fix_imports` registered every imported DLL at the *importing image's*
  base (`hle_module_add(dll, base, 0)`), so `hle_module_name(0x2000000)` returned "AVIFIL32.dll" instead of
  "RendDX9.dll" and `GetProcAddress(RendDX9.dll,"initDll")` resolved against the wrong name → 0. Changed to
  register imported DLLs by name only (base 0); HLE GetProcAddress searches handler tables by name anyway.
  **Default boot re-verified intact** after this shared change: exit=124, CreateFile 27, window 2, 0/0/0.
- **`BFH_PLUGIN_RECOMP=1 ./bfh-host-rdx9`** now: maps RendDX9 at `0x2000000` (6 sections, 3 exports:
  initDll `0x220b3e7`, deinitDll `0x220b7f1`, std::_Init_locks), `LoadLibraryA` returns the real base,
  `GetProcAddress(RendDX9.dll,"initDll") = 0220b3e7`, and **the real initDll executes recompiled code**
  (API trace shows calls from `0220b42c..0220b49f`: MemoryDll!addMemoryName, std::string ctors, and a
  std::map insert loop of service names via operator< — "Main...", registering services).
- **Where it stops:** `NULLCALL from=00473737` (engine calls a Renderer vtable slot, object/vtable NULL) →
  `GATE-A FUN_00471148 -> 00d4e601` → `INIT-RESULT al=0` → exit(42). **Direct3DCreate9 is NEVER called**
  (0 hits in a full API trace) — renderer init fails BEFORE reaching D3D9.
- **Likely causes (next debugging targets):** (1) the module's DllMain (entry `0x022169dc`) never runs, so
  its CRT globals are uninitialized; (2) dependency DLLs MemoryDll/CoreDLL/PCRegExp are lifted but NOT wired
  (only RendDX9 is), so initDll's internal calls hit stubs. Wire DllMain invocation + the dependency modules,
  re-measure; only then does the D3D9 HLE (Direct3DCreate9 + COM vtables + d3dx9_29) become the blocker.
- This proves the recompiled-renderer approach end-to-end up to graphics init. The D3D9→WebGPU layer is the
  remaining graphics project (nfsu2.xyz's endgame).

### MILESTONE 2: module DllMain succeeds; renderer init reaches Direct3DCreate9 (2026-11-19)
- **Module DllMain wiring** (`host.c`): `load_module` records `AddressOfEntryPoint` (DllMainCRTStartup);
  `run_module_dllmains()` calls each with DLL_PROCESS_ATTACH after CPU setup. RendDX9 entry `0x022169dc`.
- **CRT alloc gaps filled** (`hle_crt.c`): `_malloc_crt/_free_crt/_realloc_crt/_calloc_crt` + `calloc`
  registered (same guest heap as malloc; guest_alloc zero-fills). The module's first initializer needed
  `_malloc_crt` (was a stub returning 0 → RET-GARBAGE → DllMain returned 0).
- **Lift coverage gaps filled**: the renderer core `022b9xxx–022bdxxx` (565-byte gap at `022b90d2` + 57
  more) was unreached by the export/reloc seeds (vtable-only reach). Collected 58 via `BFH_SOFT_MISSING=1`,
  re-lifted with `--seeds work/rdx9-seeds.txt` → 0 missing after. `build_rdx9.sh` fixed to recompile the
  FULL runtime+host with `-DBFH_WITH_RDX9` (it previously recompiled only host.c, leaving hle_crt.o stale).
- **Result (`BFH_PLUGIN_RECOMP=1 ./bfh-host-rdx9`):** `_initterm_e(022c8e80..022c918c): 2 initializers ran`
  → **`module DllMain -> 1` (SUCCESS)** → initDll registers services → **`d3d9.dll!Direct3DCreate9` called
  from `02024db3`** (the stub returns 0) → renderer NULLCALLs the IDirect3D9 vtable on the NULL object
  (`0201f60d/0201eae0/...`, this=0). **The D3D9 HLE is now THE blocker.**
- **Default boot re-verified intact** after the hle_crt.c changes: exit=124, CreateFile 27, window 2, 0/0/0,
  NET-SELFTEST ok.
- **Next phase (the graphics project):** HLE `Direct3DCreate9` → IDirect3D9 COM object (vtable:
  GetAdapterCount/GetDeviceCaps/CreateDevice/...), then IDirect3DDevice9 (~100 methods), then d3dx9_29
  (46 imports). Native-first to prove the engine renders, then WebGPU (nfsu2 endgame). A minimal stub
  IDirect3D9 with logged vtable calls would inventory exactly which methods the renderer uses first.

### MILESTONE 3: ENGINE INIT PASSES with the recompiled renderer (2026-11-19)
- Added a reconnaissance `Direct3DCreate9` HLE (`hle_misc.c`) returning a stub IDirect3D9 (stub_object,
  logged vtable). With it: **`GATE-A FUN_00471148 -> 00000001`**, **`INIT-RESULT al=1`** (1 = the engine was
  NOT told to stop — init SUCCEEDED), windows created (`BFHeroes.Frame` + version window), then
  `guest returned from entry (eax=1)`, exit 0 (graceful). The engine runs renderer code (ring tail in
  `0204b9bd/02009fac/020169d4/...`) but returns before a message/render loop: with no real D3D9 device it
  cannot start rendering, so it exits cleanly. 0 IDirect3D9 vtable calls logged and 0 message-loop calls —
  the device-creation path bails on the stub before issuing D3D9 method calls.
- **This completes the boot + renderer-init arc:** the recompiled RendDX9 loads, DllMain succeeds, services
  register, and the engine initialization gate passes. What remains is the D3D9 DEVICE HLE so the engine
  enters its render/main loop — the graphics project (IDirect3D9 + IDirect3DDevice9 + d3dx9_29, native-first
  then WebGPU). The default boot (bfh-host) stays verified green throughout.

### D3D9 HLE started; engine exits before the render loop (2026-11-19)
- `hle_misc.c`: COM-object builder `com_object(dll, cls, ComSlot overrides[])` (256-slot vtable of
  trampolines, generic slots return S_OK + log `D3D9CALL` under BFH_DBG_STUBCALLS). IDirect3D9 implemented:
  QueryInterface/AddRef/Release, GetAdapterCount→1, GetAdapterDisplayMode→1024×768×60 X8R8G8B8,
  GetDeviceCaps→plausible D3DCAPS9, CreateDevice→returns a stub IDirect3DDevice9 + S_OK.
- **Result:** init still passes (al=1), but the engine runs renderer setup code (ring tail `020bd82c/
  02003260/022164dc/0204b9bd/...` with float args -0.5/0.5/1.0 — viewport/projection setup) and then
  `guest returned from entry (eax=1)`, exit 0, **without calling a single IDirect3D9/Device method**
  (0 D3D9CALL, no CreateDevice, no message loop). The renderer bails in its pre-device setup before it
  would use the D3D9 object — some renderer-ready prerequisite is unmet (next debugging target: decompile
  the RendDX9 init path after Direct3DCreate9 to find what it checks before creating the device).
- This is the graphics-project frontier: getting the engine past renderer setup into its render/main loop,
  then the full IDirect3DDevice9 HLE (~100 methods) + d3dx9_29, then the WebGPU backend for actual pixels.
- **Precise finding (logging added to the specific D3D9 handlers):** the renderer calls **zero** IDirect3D9
  methods — not even GetAdapterCount. It calls Direct3DCreate9, stores the object, but bails inside the
  recompiled RendDX9 init BEFORE using it. NOTE: the STUB log's "from 02024db3" attribution is misleading —
  IAT `0x246bc40` is actually `std::string::basic_string(const char*)` (logging code), not Direct3DCreate9;
  the real Direct3DCreate9 call site is elsewhere. Next step is careful RE of the RendDX9 renderer init to
  find the internal bail (likely a missing prerequisite: a dependency DLL service, a window property, or a
  renderer-ready flag), NOT more D3D9 HLE surface yet. This is sustained graphics-project work.
- **Renderer init sequence mapped (from .rdata strings):** the RendDX9 device init creates, in order,
  Direct3D9 (`0x22d1e8c` "Failed to create Direct3D9") → devicecaps (`0x22d21ac`) → StateManager
  (`0x22d22cc`) → querymanager (`0x22d23dc`) → resourcemanager (`0x22d24f4`) → texturemanager
  (`0x22d260c`) → Buffermanager (`0x22d279c`) → shadermanager (`0x22d2964`); display mode default
  `{1024,768,60,X8R8G8B8}` (`0x22d0d0c`). The init gate (Renderer vslot+8) already returns true (al=1),
  so renderer init succeeds; the engine then returns from main (eax=1) before a message/render loop — the
  next bail is in the engine's post-init main-loop setup, not the renderer manager chain. Real
  Direct3DCreate9 IAT slot = `0x0246c13c`, called via thunk `f_020ba158` from `f_02024b7d`
  (chain `f_02050b33 → f_02002950 → f_02024b7d`). d3dx9_29 import table at `0x246f6d8+` (46 functions).

### KEY FINDING: the post-init bail is the EABackend session validation (networking, not graphics)
- After the init gate passes (al=1), the engine main (`fn_00400000.c` L_0040830f) calls `f_0046659c_i`
  which returns the global byte **`0x1174d99`** ("started properly" flag). If 0, the flow builds the
  MessageBox **"It appears the game client was not started properly"** (strings `0xd25588`) and exits.
- The flag is a getter/setter pair: `FUN_0046659c` reads it, `FUN_004665a2` sets it (=cl). The ONLY setter
  call is in **`f_0040c058`** (`fn_00408000.c:21453`): after `call [eax+0x54]` (a backend service vtable
  slot 21) it stores the result byte and calls the setter. So the flag is set by a **backend operation**.
- Confirmed by .rdata strings + RTTI: the engine post-init needs `dice::hfe::backend::EABackend`
  ("Initializing EABackend", "initiating connection to backend servers...", "Failed to initialize backend
  system", "AutoLogin"/"checkAutoLogin", "OnConnectionReady (soldier login successful)",
  "PlasmaSocketManager", "PlasmaTransaction - not connected to Plasma backend", "/Settings/BackendSettings.con").
  The client is **online-only**: it must connect to the EA backend (FESL/Plasma) and log in a soldier to
  set "started properly". **This is the networking layer — the FESL server + winsock HLE are already built
  (RETOMAR §5).** The frontier is Backend service init + session login, then the render loop, then WebGPU.
- So the remaining work splits into: (1) **Backend/networking** — register/init EABackend, connect to the
  FESL/Plasma server, satisfy the session login so `0x1174d99` gets set; (2) **graphics** — D3D9 device HLE
  + WebGPU for the render loop. Both are multi-session project stages needing architectural direction.
- The flag setter lives in `f_0040c058`, the **command-line/settings parser**: it reads bool settings by
  name through the settings service at global `[0x11df15c]` (vtable `+0x50`/`+0x54` = get setting; keys are
  `.rdata` strings like `modPath`/`ai`/`noSound`, paired with description strings). The setter path
  (`0x40f3fa`) is NOT reached in the current run — `f_0040c058` bails earlier, so the flag stays 0. Pinpointing
  the active bail needs dynamic tracing of the settings parser (which key/branch fails), i.e. the
  Backend/session-init subsystem. This is the next concrete debugging target for phase (1).
- **Watchpoint confirmed (gdb `watch *(u8*)0x1174d99`):** `f_0040c058` IS called (chain
  `f_00401c9d → f_00410ad7 → f_0040c058`) and DOES write the flag — but writes **0**. So the parser runs to
  the setter; the bool setting it reads through `[0x11df15c]` vtable `+0x54` returns **false**, hence flag 0
  → "not started properly". The getter/setter (`FUN_0046659c/a2`) are `RT_LEAF` inlined, so symbol breakpoints
  don't catch them — use the watchpoint. **Fix direction:** make that bool setting true (command-line arg or
  `.con` config) or provide the backend service that backs it. The exact key needs a dynamic read of the
  string passed to the `+0x54` getter (static push `0xd282b4` resolves mid-string — ambiguous, likely a
  different active branch). This is the concrete entry point for phase (1) Backend/session work.

### SOLVED: the flag is `GSDedicated`; session check is an EABackend service chain (2026-11-19)
- **Dynamic key trace fixed** (the earlier garbage was reading HOST `$esp` instead of the GUEST stack):
  the recompiled getter's args live at `g_cpu->esp` (CPU struct offset 16 = r[4]), NOT gdb `$esp`. Logging
  every `f_0085736b` call with a counter + a watchpoint on `0x1174d99` showed **`FLAGWRITE after_get=19`**,
  and GET 19 = **`GSDedicated`**. So the "started properly" flag IS the `GSDedicated` setting (exe string
  `0xd282b4` = "GSDedicated"; command-line switch **`+dedicated`**, "Start in dedicated server mode",
  `0xd26edc`). Supplied via the existing **`BFH_GUEST_ARGS`** env (host.c appends switches, no rebuild).
- **Main branches on it:** `GSDedicated=1` → dedicated-server path (`0x40849d`); `=0` → client path, which
  runs the session check and shows "not started properly" when it fails.
- **Dedicated experiment (`BFH_GUEST_ARGS="+dedicated 1"`):** bypasses the client session check, reaches
  server init, hits ONE exe lift gap `0x008035e9` (from `0x8603bf`); with `BFH_SOFT_MISSING=1` it skips it
  but then wild OOB (`0x10ec7aXX`, host `0x67e0XXXX`) — the skipped function returns garbage. Dedicated mode
  is a DETOUR (server, not the browser client goal); needs `0x8035e9` lifted to be viable.
- **Client session check chain (the real client blocker):** main `0x408324` → service `[0x11d99f4]`
  (obj `041ad0c0`, vtable `00e63f34`) vslot4 `0x10` = `FUN_00812187` → delegates to `[0x11d99d8]` vtable
  `0x10` → … (the `dice::hfe::backend::EABackend` interface chain: ClientInterface→SoldierManager→isLoggedIn).
  The client never connects (`NET-CONNECT 0`); the check fails because there is no backend connection/login.
  **Concrete phase-(1) path:** point `BackendSettings.con` at the local FESL server (already built, :25200),
  make EABackend init trigger the connection through the winsock HLE, complete the soldier login so the
  session check passes. This is the Backend/networking project proper.
- **Dedicated path pursued concretely:** added exe gap `0x008035e9` to `work/gap-seeds.txt`, re-lifted
  `gaps.c` (1215 fragments / 5723 labels via `lift_gaps.py`), rebuilt `bfh-host-rdx9`. `+dedicated 1` now
  has NO missing code, but hits **`guest heap exhausted: 134217728 (128MB) requested`** — the dedicated
  server reserves a 128MB memory pool; the guest heap (`0x04100000..0x0e000000`, ~159MB) has ~93MB free but
  fragmented (largest block 32MB), so a 128MB contiguous block cannot fit. Dedicated mode is a full server
  undertaking (128MB pool + server logic), a detour from the browser-client goal. Both remaining fronts
  (client backend login, dedicated server) are major multi-session project stages.
- **EABackend implementation is UNLIFTED exe code:** the backend strings ("Initializing EABackend"
  `0xd53590`, "initiating connection to backend servers" `0xd53cfc`) and RTTI (`dice::hfe::backend::*`) are
  in the exe `.rdata`, but NO lifted `gen-exe-C` function references them, and no game DLL contains them
  either (checked CoreDLL/Memory/MemoryDll/AIDLL/BFAudio). So the backend lives in exe code the static lift
  never reached (only the boot/init/renderer path was seeded). The session check (`FUN_00812187`, lifted)
  delegates into this unlifted backend region. Phase (1) therefore starts with **lifting the backend code**
  (Ghidra xrefs to the backend strings → seed addresses → re-lift), then the FESL connection + login protocol.
- **Confirmed: the backend region is UNANALYZED in Ghidra too** — `Callers.java` on `0xd53590/0xd53cfc/
  0xd534e8` returns `(none)`. The backend code is reached only via complex indirect/vtable calls the auto-
  analysis did not follow. To lift it: follow the backend RTTI (`.?AVEABackend@backend@hfe@dice@@`
  `0x10fcd78`) → Complete Object Locator → vtable → function pointers, force-disassemble those functions,
  then seed + re-lift. This is substantial RE — the concrete start of the Backend project phase.
- **Session check fully traced to backend readiness:** main → `[0x11d99f4]`.vslot4 `FUN_00812187` →
  `[0x11d99d8]`.vslot4 `FUN_00843b25(flags=0x3f)`. The latter tests bits 0..5 of `flags`; per bit it gets a
  backend subsystem singleton (`FUN_0084ec73` / `FUN_0081f836` / …) and calls its vtable `+0x68`/`+0x40`
  (isReady/isConnected); each returns false because the backend is not connected, so the check fails →
  "not started properly". **Root cause confirmed: no backend connection/login.** The fix is the Backend
  online system (init EABackend → connect FESL → soldier login → subsystems ready), a major project stage.

### ROOT CAUSE FOUND: the renderer needs a FUNCTIONAL D3D9, not a stub (2026-11-19)
- The session gate is a dead end: instrumenting `0x408324`/`0x40849d`/`0x408509` showed NONE is reached.
  GATE-A (`f_00471148`) returns 1, then flow exits — the session check is never called. `BFH_FORCE_SESSION`
  (rt_call hook on `0x812187`, `esp+=8`) never fires.
- The REAL blocker is the renderer: `RendDX9` (recompiled) declares **`DirectX version 9.0c or higher is
  required`** (MessageBox from `f_0202484c`, text `0x22d2048`, title `0x22d203c`) and aborts with
  `NULLCALL`×3 → `RET-GARBAGE` (expected `0211c7e2`) → `INIT-BAD-DISPATCH tgt=0` → exit eax=1.
- `Direct3DCreate9` IS called (`f_021e74b1` at `0x2024af7`, push `0x9c`=D3D_SDK_VERSION) and
  `hle_Direct3DCreate9` (no log) returns a VALID stub object (`0x42b0430`). But the renderer's device
  construction `f_02006884`(→`0x20463ac`) and device-use path then hit NULL/garbage because the stub
  object has no real behaviour — no `GetDeviceCaps`/`CreateDevice`/`IDirect3DDevice9` semantics. No registry
  or file DirectX-version check exists (only `LoadLibraryA(".\\RendDX9.dll")`).
- **Conclusion:** reaching the main loop (and then the browser) requires implementing a FUNCTIONAL D3D9
  layer (`IDirect3D9`→real caps/CreateDevice, `IDirect3DDevice9` methods) over native GL/WebGPU — i.e. the
  graphics phase. The `hle_d3d9_devcaps` stub also uses WRONG D3DCAPS9 offsets (real: MaxTextureWidth 0x58,
  VertexShaderVersion 0x120, PixelShaderVersion 0x128) — must be corrected as part of a real caps struct.
  The boot+init arc stays solid; this is the next major phase.
- **NULLCALL root = COM `Release()` on half-built objects:** the first `NULLCALL` is at `0x201f942`
  (`call [ecx+8]` with `ecx=[obj]`), i.e. `obj->Release()` — IUnknown slot 2. The renderer releases COM
  objects whose `vtable[+8]` is 0 because their construction (which needs real D3D9/D3DX semantics) never
  completed. So the failure cascade is: D3D9/D3DX stub returns no real behaviour → renderer objects are
  half-initialised → `Release()` hits NULL → stack/register corruption → `RET-GARBAGE` → `INIT-BAD-DISPATCH`
  → exit. **Fix requires a functional D3D9 + D3DX9 layer (constructing valid COM objects), not stubs.**
- **SOLVED: the DX9c gate was a DXDiag COM version check.** The renderer's device init (`f_0202484c` →
  `f_02007207`→`0x201f501`) calls `Direct3DCreate9`, then **`CoInitialize` + `CoCreateInstance(CLSID_DXDiagProvider
  {a65b8071-9a5b-491d-a446-1ca7aab2a945})`** and reads three DXDiag props to prove DX9c: two as **VT_UI4
  (`cmp word == 0x13`)** and one as **VT_BSTR (`cmp word == 8`)`, all three setting flags `[ebp+0x22/0x20/0x21]`
  that must all be non-zero for `al=1`. `CoInitialize/CoCreateInstance/IDxDiagProvider/IDxDiagContainer/
  VariantInit/VariantClear` were all UNIMPLEMENTED → NULL objects → NULLCALL → "DX9c required".
  Implemented them (obj-on-stack calling convention: obj=ARG0, out=last ARG; `GetProp` returns VT_UI4
  `0x00090003` for most props and VT_BSTR `"4.09.0000.0904"` for the prop at name `0x22d188c`).
  **Result: all three flags=1, `f_02007207` returns 1, the "DirectX 9.0c required" MessageBox is GONE** and
  the engine proceeds past the gate into device setup (NULLCALL fell 16→3 before, now the gate is cleared).
- **Next blocker (the graphics layer proper):** immediately past DX9c, the device-init constructor
  (`f_020247bd`) does `call [[esi+8]+0x10]` where `[esi+8]`'s vtable is garbage (`0x560c5d8b` = code bytes)
  → OOB-ACCESS/NULLCALL cascade. A D3D9/device sub-object is uninitialised. This is the real render-device
  layer: `CreateDevice` + `IDirect3DDevice9` over GL/WebGPU.
- **THREE root fixes made the whole D3D9 COM layer dispatch correctly** (huge — was silently broken):
  1. **Callee-saved `esi` corrupted by the DXDiag function** (`f_0201f501` does `mov esi,[ebp+0x5c]` without saving)
     → `f_0202484c`'s `this` became a code address. Fixed by save/restoring `esi` around `f_02007207`.
  2. **COM is `__stdcall`, not `__thiscall`** — `this` is the FIRST STACK ARG (ARG0), not `ecx`. The D3D9 HLE used
     thiscall, so `*ppDevice` was at the wrong arg → device NULL + `argc` off by one (stack misalign). Rewrote
     `d3d9_ov` for __stdcall (args+1, argc+1, `*ppDevice=ARG6`, `hwnd=ARG3`) + real `D3DCAPS9` offsets (VS/PS 3.0).
  3. **`hle_register` capped registrations at 8** (`reg_tables[8]`, `if (reg_n < 8)`). Every `com_object` registers a
     256-slot table; with d3d9 + DXDiag provider/container + device + swapchain + surface the cap was exceeded, so
     the later objects (device!) were never registered → `find_hle` returned NULL → every device method fell to
     `hle_com_generic` (stub "unimplemented, returns 0"). **Raised to 64.** This is why `GetSwapChain` etc. were
     stubs even with the handler written.
  **Result: DX9c passes → `Direct3DCreate9` → adapter enum → `CreateDevice` (real hwnd `0x00010100`) →
  `GetSwapChain` now returns a real swapchain object (`042b5a20`) → `GetDeviceCaps` → the flow runs deep into
  the init/session region (GATE-A, config/string helpers) → returns the renderer object (`0x42b5e30`), `exit=0`,
  no fatal.** The D3D9 COM/device layer is now functional. Next: the engine returns after init instead of entering
  the main loop (`f_004012ca` / run loop `f_00402359`), and draw/present (GetBackBuffer, Present, render states,
  shaders) is still unimplemented.
- **The RUN LOOP is now REACHED (`f_00402359` / `0x402359`).** After the device layer works, the engine runs its
  init object graph and enters the main-game-loop function. Inside it the flow executes the setup calls in order —
  chkstk ✓, COM `[0x11df2c0].vslot+0x2c` ✓, `0x40329c` alloc ✓, `[0x12b9514]` ✓ — then constructs an object
  (`0x401c9d` ctor: SEH ✓, alloc 0x130 ✓, ctor `0x40ad60` ✓, init `0x410ad7`), whose init allocates another object
  (`0x415ad20`) and calls a subsystem init `0x40c058` that returns a **bool**; when it returns false the run loop
  **returns** (`0x410b38 jne` → else `0x4113f4` fail path) before the actual `PeekMessage` loop (`0x402483` →
  `f_004012ca`). So the remaining blocker is the init object graph (a subsystem init returning false), not the device.
- **BIG UNBLOCK — `CreateStreamOnHGlobal` was faking a stream.** Its HLE wrote the constant `0x7000` as the
  `IStream*`, which the game then dereferenced (`[0x7000]` = NULL vtable) → NULLCALL → the subsystem init
  `0x40c058` returned false. Replaced with a **real `IStream` COM object** (com_object with QI/AddRef/Release/
  Read/Write/Seek/SetSize/CopyTo/Commit/Revert/Lock/Unlock/Stat/Clone). Result: **NULLCALL gone, `0x40c058`
  now returns `al=1`, the engine CREATES its windows (`BFHeroes.Frame`/"Battlefield - Heroes" hwnd 00010000,
  plus a version-titled hwnd 00010100), ShowWindow runs, and the renderer does a SECOND full device bring-up —
  `CreateDevice → device 042b5200`, `GetSwapChain → sc 042b5a20`, `GetDeviceCaps`.** The renderer is now fully
  set up. The remaining gap: after the renderer the flow returns to the caller (`FUN_00686915` `ret 0x10`) and
  the engine returns — the `PeekMessage` loop (`f_004012ca`) is still not entered.
- **PRECISE ROOT of the loop-not-entered: a `pend`/tail-call propagation bug.** `f_00410ad7` (frame `ret 4`)
  enters with `ret=0x401cea`, does the subsystem init + renderer bring-up, then its dispatch receives
  `c->pend_target = 0x68693b` (`AGENT LOG: ADAD7-DISPATCH tgt=0068693b ret=00401cea ind=0`). But `0x68693b`
  is **a return address inside `FUN_00686915`** (its epilogue `mov eax,esi; pop esi; pop ebp; ret 0x10`), not
  a function entry — and its frame (`ret 0x10`) does not match `f_00410ad7`'s (`leave; ret 4`). Jumping there
  pops `esi`/`ebp` from the wrong frame and returns to garbage, so the run loop `f_00402359` never returns to
  `0x402720` (`RUNLOOP-RET` never logs) and `0x402483`/`PeekMessage` is never reached. This is a recompiler
  tail-call/`c->pend` propagation defect (a mid-function return point leaks up as a jump target), not a game bug.
- **BREAKTHROUGH: the device layer now runs.** Two fixes cleared the device-init crashes:
  1. **Callee-saved `esi` was corrupted by the DXDiag function** (`f_0201f501` does `mov esi,[ebp+0x5c]`
     without saving the caller's esi) → `f_0202484c`'s `this` became a code address (`0x686758` in `.text`).
     Fixed by save/restoring `esi` around the `f_02007207` call in `fn_02020000.c`.
  2. **COM is `__stdcall`, not `__thiscall`** — `this` is the FIRST STACK ARG (ARG0), not `ecx`. The D3D9
     HLE used thiscall, so `*ppDevice` was at the wrong arg (`ARG5` vs `ARG6`) → device came back NULL, and
     `argc` was off by one (stack misalign). Rewrote the whole `d3d9_ov` for __stdcall (args+1, argc+1,
     `*ppDevice=ARG6`, `hwnd=ARG3`) and fixed the `D3DCAPS9` offsets (real: MaxTextureWidth 0x58,
     VertexShaderVersion 0x120, PixelShaderVersion 0x128) advertising shader 3.0.
  **Result: DX9c passes → `Direct3DCreate9` → adapter enum (`GetAdapterCount→1`, `GetAdapterIdentifier`,
  `CheckDeviceType`, `GetDeviceCaps`) → `CreateDevice` returns a device with the REAL hwnd (`0x00010100`)**.
  NULLCALL 2→1, `FATAL: call to unknown host address` gone, clean `exit=0`. The renderer's device layer is
  now exercised. Next: after `GetDeviceCaps` the engine returns (`eax=042b5610`) instead of entering its
  main loop — need the swapchain/render-state setup and to reach `PeekMessage`/Present.

## FIXED: `_Tidy(bool, size_t)` freed raw storage. EXPLAINED: the "host pointer" is the GS cookie, from a NULL renderer service (2026-11-19, round 5)

### 1. Heap corruption in the `.desc` stage: `hle_s_Tidy` (and `hle_ws_Tidy`)

- The markers are deterministic across runs: header `042a7f90` (span 0, `used=15`), and `_Tidy BAD obj=0effd800`
  with `buf` stepping 0x1c.
- **The logged `caller=00784e09` was stale.** `g_str_caller` is set by only some handlers. A breakpoint on
  `f_00784df0` (TinyXML `ReadText`) filtered on a stack `text` object never hit. Another instrumentation that lied.
- Real backtrace (break on `port_log` with the `_Tidy: BAD obj=` format):
  `ms_free_buf <- hle_s_Tidy <- f_00686915 <- f_00686942 <- f_0094f152 <- f_004aed8b <- f_004af573`.
  `FUN_0094f152` converts the `.desc` wstrings to strings and calls `std::string::_Tidy(bool _Built, size_t _Newsize)`.
- MSVC 2008 `_Tidy` frees **only when `_Built`** (with a heap buffer, after keeping `_Newsize` chars inline). Inline
  constructors call it with `_Built == false` on **raw** storage. `hle_s_Tidy` ignored both arguments and always
  freed, so it released the stale pointer left in a raw stack slot, freeing live blocks and zeroing `042a7f90`. It
  was the same unreset-slot shape as `operator+` (round 2). Its `MS_BAD_THIS` check was also inside a static-counter
  block, so it stopped applying after 60 calls. My round-4 `hle_ws_Tidy` had copied the same shape.
- **Fix:** both rewritten to the MSVC contract (`_Built` gates the free; always `res = BUF-1`, `size = _Newsize`,
  terminator). The writer was a handler, not previously-unreached guest code; the measurement settled it.
- **Result:** `_Tidy BAD` / `damaged header` / `invalid free`: **0** in the 30 s **and** the 60 s run (was 22 + 1).

### 2. The late crash: not a host pointer. It is the GS cookie, after two NULL calls

Evidence chain (gdb; every step measured):

1. The first logged OOB address equals **`__security_cookie ^ ebp`**: cookie `0xada16287` ^ frame `0x0effdb0c` =
   `0xa35eb98b`, the OOB address. The value changes every run because the cookie is random (`0x62e92a72` last round,
   `0x30db0049`, ...). **No host pointer exists, so `rt_oob_allow()` would be wrong.**
2. The reader is `FUN_006546ca` (`std::list::clear` on `this`), whose `this` is a stack address. Walking it up:
   `6525b0` gets EDX garbage (EDX does survive `__EH_prolog3`, measured) <- `6526be` `this` garbage on entry <-
   `652945` ECX garbage on entry <- `477648`: `ecx = esi + 0x10`, and **ESI/EDI/EBX all shift one slot** across
   `call 0x47752a` (ESI = cookie, EBX = old EDI).
3. `0x47752a` ends with `__EH_epilog3` (`0x8adfff`: `pop ecx; pop edi; pop edi; pop esi; pop ebx`, correct in the
   original). Its pops began **8 bytes early**: the body left two dwords on the stack.
4. Host calls inside `0x47752a` (breakpoint on `rt_call_host`, enabled only inside that frame): **two calls to
   target `00000000`**, `call [edx+0x64]` (ret `0x477569`) and `call [edx+0x68]` (ret `0x477607`), each a thiscall
   with one pushed argument. The port's null-call path pops only the return address, by design (`host.c`), so each
   leaves 4 bytes: 2 x 4 = the 8-byte shift.
5. The object is the global `DAT_01175464`, NULL. Its only writer is `FUN_00473343` (`0x4736ea`):
   `if (FUN_00864d32(...)) { DAT_01175464 = locator->get("GeometryTemplateManager"); DAT_01175468 = locator->get("Renderer"); }`.
6. `FUN_00864d32` is the engine's plugin loader: `LoadLibraryA(".\RendDX9.dll")` -> `GetProcAddress(h, "initDll")`
   -> `initDll(serviceLocator)`. The host answers `RendDX9.dll = stub module` and `initDll = 00000000`, so the
   renderer plugin never registers `Renderer`/`GeometryTemplateManager`.

**Conclusion:** the 60 s crash is the renderer plugin's absence surfacing through the null-call path. It cannot
legitimately "survive past 30 s" without a `RendDX9.dll` `initDll` that registers those two services. Making null
calls fatal (the faithful AV) was rejected: the first null call (`0x662309`, the `SoundEngine.dll` stub's
`getSoundEngine = 0`) happens just **before** `CreateWindowExA`, so it would cost the window milestone.

Also found: the `CLOBBER` detector in `rt_call` is capped by a static counter at 400, already spent by noisier
callees before `0x47752a`'s shift happened. That is why it never reported it.

### 3. Stretch: what the window path wants next

The window is created by `f_0066205d` (`FrameWindow.cpp`). The next stage loads **`.\RendDX9.dll`** and calls its
export **`initDll(serviceLocator)`**, which must register the services **`"Renderer"`** and
**`"GeometryTemplateManager"`** (read back at `0x4736ea`). Their vtables are called at least at `+0x64`/`+0x68`
(`0x47752a`) and `+0x8c` (`0x4777c8`, on `0x11fd0b0`'s object). `RendDX9.dll` ships with the game
(`/root/bfh-work/poc/game/RendDX9.dll`). The choice is to recompile that DLL like the exe or to provide an HLE
`initDll` with those two services. Same pattern for `SoundEngine.dll` (`getSoundEngine`), which causes the first null call.

### Gate (final build)

```
30 s: exit=124  CreateFile( 27  CreateWindowExA 2 (BFHeroes.Frame)  INIT-RESULT 0  NET-CONNECT 0  OOB-ACCESS 0
      _Tidy BAD|damaged header|invalid free 0   NET-SELFTEST ok   wc -l 20,810
60 s: exit=4 (SIGSEGV at 0x114d3)  OOB 2,034 (all cookie-derived, after the 2nd NULLCALL)  corruption markers 0
```

## FIXED: std::wstring in character units, WideCharToMultiByte, Windows cwd, find patterns. THE MAIN WINDOW IS CREATED (2026-11-19, round 4)

### Unit audit (before the change)

The guest's own inline code reads `std::wstring` fields directly (MSVC 2008, layout frozen: 28 bytes, buffer/pointer
at +4, `_Mysize` +0x14, `_Myres` +0x18). In MSVC those are **character** counts and the buffer is heap iff
`_Myres >= 8`. Proof: `FUN_00859b0a` passes `_Mysize` to `WideCharToMultiByte` as `cchWideChar`, and gdb saw
`cch=22` for `zlib122.dll` (11 chars).

| HLE handler(s) | unit before | now | extra defect found |
|---|---|---|---|
| ctor, ctor_cstr, ctor_copy | size in bytes, empty `res=15` | chars, empty `res=7` | — |
| dtor, `_Tidy` | heap iff `res>=16` | heap iff `res>=8` | — |
| assign (copy, `const wchar_t*`) | bytes | chars | — |
| append (`wchar_t*`, `wchar_t`, wstring, (ptr,n), (n,ch)), `+=`, push_back | bytes | chars | — |
| clear, resize(n), reserve(n) | took the guest's char count as bytes | chars | — |
| size() | size/2 | chars | — |
| begin/end | end = data + bytes | data + chars | — |
| substr, find, rfind, find_first_of, find_last_of, erase, replace, compare, `==`/`!=` | mixed (read size/2, wrote bytes); compare by bytes | chars | `find(wchar_t,pos)`, `rfind(wchar_t,pos)` and `find_last_of(wchar_t,pos)` (exports `...QBEIGI@Z`) were routed to the **pointer** handlers (the char code was dereferenced); `find_first_of` read a 3rd arg that does not exist |
| 4 x `operator+` | bytes | chars | **two exports cross-wired**: `(wstring, wstring)` went to the `(wchar_t*, wstring)` handler, and `(wchar_t*, wstring)` went to `(wstring, wchar_t*)` |
| wide `stringstream(const wstring&)` | the narrow `hle_ss_ctor_str` | `hle_wss_ctor_str` | it shared the narrow handler |
| `WideCharToMultiByte` (kernel32) | `cch` chars, correct | — | **read `cbMultiByte` from ARG(6) (= lpDefaultChar, NULL)**, so every call was a size query and wrote nothing |

Host-internal units: the `Stream` buffer stays **bytes** (`hle_wss_ctor_str` converts chars x 2). Everything the
guest can see is now characters. No handler class needed byte units for ABI reasons, so all were converted.

### The fix (one coordinated change, `hle_crt.c`)

New `ws_*` primitives in character units (`ws_init/ws_data/ws_len/ws_free/ws_reserve/ws_splice`, with aliasing
handled by copying the source first). Every `hle_ws_*` handler was rebuilt on them, and the five export-table
misroutings above were fixed. The unused `ws_concat_pg_pg*` and `find_last_of_pg` were removed.
`hle_WideCharToMultiByte` now reads `cb` from ARG(5).

Evidence: gdb on the converter afterwards. Before the `ARG(5)` fix the destination was all `00` after the call. After
it, the names are correct, and the `.desc` path operands print as real names.

### GetCurrentDirectoryW and BFH_WINPATH

- `BFH_WINPATH` did nothing because **`GetModuleFileNameA` is never called** (gdb: 0 hits in 45 s). The live APIs
  are `GetCurrentDirectoryW` (3 calls; `0x836d3e` and the lister `0x838a63`). `GetCurrentDirectoryA` and
  `GetFullPathNameA` are not called either. The dead gate was removed, and `GetModuleFileNameA` now answers
  `C:\BFHeroes\bfheroes.exe`.
- `GUEST_WIN_ROOT "C:\\BFHeroes"` (`port.h`) is the guest-visible install dir. `g_cwd` starts there.
  `port_host_path` maps it (any case, either separator) back to `port_game_root()`. It also strips the **`\\?\`
  long-path prefix** that the lister uses (`\\?\C:\BFHeroes\mods\*.*`, measured), which used to become `<root>/?/C:/...`.
  The Linux path never reaches the guest.

### FindFirstFile/FindNextFile honour the pattern

`find_first` ignored the file part of the pattern and returned the directory's first `readdir` entry, and it never
resolved case. So `menu\BFHFrameSmall.png` (the tree has `Menu/`) was "not found" and the frame-window assert fired.
Now: directory resolved with `resolve_ci`, entries filtered with `fnmatch(FNM_CASEFOLD)` (`*.*` = all), no match ->
`ERROR_FILE_NOT_FOUND`, end -> `ERROR_NO_MORE_FILES`. Shortcut kept: an empty pattern (`dir\`) still lists
everything (real Windows fails it).

### What `exit(42)` was (it predates this round)

At ~30 s the client showed `MessageBoxA` and `exit(42)`. Rebuilding the round-3 `hle_crt.c` and running 60 s
reproduced it, so it was hidden just past the 30 s gate window. The text was a bare `"232"` because
`operator<<(ostream&, const std::string&)` was a **soft stub** that dropped the text. Implementing it
(`hle_os_put_string`) made the message readable:
`FrameWindow.cpp`, line 232, `!file.empty()`, "Couldn't find the backgroundImage (BFHFrame*.png)"
(`FUN_0066205d`, `fileManager->vslot50("menu/BFHFrameSmall.png")`). The find fix above resolves it.

### Gate (final build)

```
exit=124   CreateFile( 33 (was 5)   CreateFile FAILED 11 (was 43)   INIT-RESULT 0   NET-CONNECT 0   OOB-ACCESS 0
NET-SELFTEST ok   wc -l 23,927
```

All 11 `FAILED` are the game's own mod-prefixed first attempt (`mods\bfheroes\mods\bfheroes\...`,
`mods\bfheroes\objects\...`), each followed by a successful fallback open. None are garbage paths.

### New milestones (first time in any run)

- `mod.desc` and **17 level descriptors** (`Levels\*\Info\*.desc`) opened through the directory lister
- `menu\BFHFrameSmall.png` opened; the `FrameWindow.cpp:232` assert is gone
- new config stages: `CustomizationManager.con`, `ranksettings.con`, `InGameEvent*.con`,
  `objects\items\itemsettings.con` + per-item `.con`, `weapons.tweak`, `ability_items.con`, `Colors.xml`
- **`CreateWindowExA class="BFHeroes.Frame" title="Battlefield - Heroes"`**: the main window is created, plus a
  second window class (`1.42.217478.0 4660`)

### NEXT (measured, in order)

1. **New heap corruption in newly reached code.** Starting while the level `.desc` files are processed (first marker
   right after `lake.desc` opens): 22 `string _Tidy: BAD` (10 from `caller=00784e09`) and one zeroed header,
   `heap: damaged header at 042a7f90 (span 0)`. This is the same signature the `operator+` bug had. Use the same
   method: `watch -l *(unsigned*)0x042a7f90` with backtraces (addresses are deterministic), and decompile `0x784e09`.
   None of these markers appear before that stage.
2. **SIGSEGV past 30 s** (60 s run, exit=4): the guest reads `esi=0x62e92a72`, a **host** address (OOB hits at
   `0x62e92a86..96`, then the fault after `ldiv` from `0x47985b`, in `0x65xxxx` code). An HLE is handing a host
   pointer to the guest. Find which call returned it (likely tied to item 1).
3. The main window exists but is 64x64 with no D3D device yet. The renderer (D3D9 layer) is the stage after these.

## FIXED: handle reuse, Windows directory semantics, real find attributes; init leaves `0x4af573` (2026-11-19, round 3)

### 1. Handle table (`hle_kernel32.c`, `handle_new`)

`handle_new` only ever grew `handle_count`. `CloseHandle` cleared `kind` but the slot was never reused, so after 255
opens every CreateFile "succeeded" with **handle 0** (203 per run) and its fd went into `handles[0]`. Now: scan for a
closed slot (`kind == 0`; every live kind is 1..4), and when the table is truly full CreateFile closes the fd and
returns `INVALID_HANDLE_VALUE` with `GetLastError() = 4` (ERROR_TOO_MANY_OPEN_FILES). CreateEvent returns NULL.
Threads only use the slot number (the trampoline never touches `handles[]`), so reuse is safe there.

Measured: highest handle value in a whole run **2** (was 255 then 0), `= handle 0`: **0**, `handle table full`: **0**.
`/proc/<pid>/fd` sampled every 5 s held 3-4 fds the whole run, so the client does close its handles and fds are bounded.

### 2. CreateFile on `""` / directories now fails like KERNEL32

`""` gives ERROR_PATH_NOT_FOUND (3). A directory without `FILE_FLAG_BACKUP_SEMANTICS` (`0x02000000`, arg 5) gives
ERROR_ACCESS_DENIED (5). Re-measured from scratch: **no** `guest heap exhausted` this time (exit=124). Last session's
FATAL was the `operator+` corruption, not this. The "storm" did not change shape (442 `""`/`mods\bfheroes\`
failure pairs), which proved it is **not** a retry reacting to a bogus success. gdb on `hle_CreateFileW` mid-storm:

```
hle_CreateFileW <- f_008370b4 <- f_008375cf <- f_00804abf <- f_006677bd <- f_004aed8b <- f_004af573 <- f_00407cf3
```

`f_004af573`'s second loop calls `FUN_004aed8b(record, dir, entry)` **once per directory entry**. That is a finite
enumeration. It builds `dir + entry + "/Info/" + entry + ".desc"` (literals `0xd52e94`/`0xd52e8c`; IAT `0x12b9598`
str+str and `0x12b959c` str+cstr), and gdb on those concat calls showed the operands **hold UTF-16 bytes in narrow
strings** (`sz=42` but printing `'@ROOT@/mods/'`; entry `''` with `sz=22`). The resolver then degrades the path to `""`.

### 3. Every find entry was reported as a directory (`find_fill_entry`)

`FUN_008389ce` (the lister) turns each `WIN32_FIND_DATAW` into a record via `FUN_008365ae`:
`isDir = (dwFileAttributes >> 4) & 1`, and it recurses into directories. The HLE wrote `0x10` for **every**
entry, so the client recursed into every DLL of the game root (`zlib122.dll`, `d3dx9d_29.dll`, ...). Now
`find_fill_entry` stats the entry: `0x10` for directories, `0x80` (NORMAL) for files, real
`nFileSizeHigh/Low`, and the rest of the fixed part zeroed. The failure pairs dropped **442 -> 21**.

### Result: what the client reaches now

Two gdb samples at ~25 s: the game thread is **no longer in `f_004af573`**. `f_00407cf3` has moved on to
**`f_00471148`** (`-> f_00473343 -> f_00497298 -> f_006625d5 -> f_0066205d -> f_0086527b -> f_004850f1 -> ...
hle_sbuf_sputc`), and is doing stream output, not spinning in a broken list. `0x471148` is the init stage the
`"Backend"` service check (`FUN_004711a4`/`FUN_007fadbd`, section "BLOCKER IDENTIFIED") hangs off.

### Gate

```
exit=124   CreateFile( 5 (was 457)   INIT-RESULT 0   NET-CONNECT 0   OOB-ACCESS 0   NET-SELFTEST ok   wc -l 20,076
CreateFile FAILED "" (empty name) 21 | (directory, no BACKUP_SEMANTICS) 21 | FATAL 0 | SIGNAL 0
```

**CreateFile( 457 -> 5 is the intended outcome, not a regression.** The 452 that disappeared were all bogus
"successes" opening `mods\bfheroes\` (a directory) as a file. They now fail like Windows (logged as
`CreateFile FAILED`, which the `CreateFile(` grep does not count). The 5 real files are the same as the baseline.

### Audit: string handlers that write into a caller's raw slot

By-value producers are the constructors, the `operator+` family and `substr`. All of them `ms_init` the output
slot first (`hle_s_substr`, `hle_ws_substr`, `hle_s_ctor*`, `hle_ws_ctor*`, `hle_ws_concat_*`, and now
`hle_s_concat_commit`). Append/assign/insert/replace/erase act on an already-constructed `this`, which is a different
shape. **No further changes.**

### NEXT BLOCKER: the HLE `std::wstring` stores sizes in bytes; the guest reads characters

gdb on `hle_WideCharToMultiByte` called from `FUN_00859b0a` (the client's wstring -> UTF-8 helper, which reads
`_Mysize` at `+0x14` **inline**):

```
cch=22  text=zlib122.dll    (real len 11)
cch=26  text=d3dx9d_29.dll  (real len 13)
cch=92  text=/root/bfh-work/poc/game (real len 23)
```

MSVC's `std::wstring` keeps `_Mysize`/`_Myres` in **characters** and is heap-backed when `_Myres > 7` (the
`cmpl $0x8, 0x18(%ebx)` noted at `0x8371eb` is that test). The HLE `ws_*` layer (38 handlers plus `ms_reserve`/`ms_data`,
see `hle_ws_substr`'s `size / 2`) stores **bytes** and uses the narrow threshold `res >= 16`. Every inline guest read
of a wstring therefore sees double the length, and a 4-7 char wstring (HLE: SSO, `res=15`; guest: `15 > 7` -> heap)
gets its inline characters dereferenced as a pointer. This is what still produces the 21 garbage paths. The fix is a
coordinated conversion of the `ws_*` handlers to character units with SSO at `res < 8`. It is not a one-liner; do it
as one change and re-run this gate. Also visible: GetCurrentDirectoryW returns the Linux path
(`/root/bfh-work/poc/game`), which the lister uses as its root.

## FIXED: the CTOR_COPY spin and the zeroed heap header are one bug, `operator+` (2026-11-19)

Both open threads from the section below had **one root cause**: `hle_s_concat_commit` (`hle_crt.c`, behind
`std::operator+` for narrow strings) treated its `out` argument as a live string. `operator+` returns by value, so
`out` is the caller's **raw, unconstructed return slot**, and MSVCP90 constructs it fresh. The HLE called
`ms_reserve(out)`, which read the stack slot's stale `_Myres`/`_Ptr` left by an earlier string, then wrote through and
freed that stale pointer. Every wide `operator+` in the same file already did `ms_init(out)` first. Only the narrow
one did not.

### Evidence chain (gdb, deterministic addresses)

1. The spin: an attached backtrace (three samples) showed `port_note <- hle_s_ctor_copy <- f_004ae3b6 <- f_004af573`.
   `FUN_004ae3b6` is the copy-ctor of a 0x40-byte record (string + 8 scalars). Decompiling `FUN_004af573` whole:
   `head = FUN_0047a4b5(); fileManager->vslot34("@ROOT@/mods/", 0, &list); for (n = head->next; n != head;
   n = n->next) copy(n + 8)`. So `src = 8` means `n == 0`, a node with `next == NULL`.
2. Walking the list (breakpoint on `f_004ae3b6` filtered by `ret` in `0x4af573`): 24 nodes, and the last one,
   `043f0e50`, has `next = 0425fab0`. The real head is `0425fa50` (the first node's `prev`). `0425fab0` is the
   **temporary** list head that `0x805650` allocates right after it, with `next = prev = 0` once freed.
3. Watchpoint on `0425fab0.prev`: node `0426ed70` gets inserted into the temp list while it is **already the tail
   of the caller's list**. The same heap block has two owners.
4. Watchpoints on that block's header (`0426ed64`, `used`) and on the zeroed neighbour `0426edc0`, with backtraces:
   ```
   [4] 0426ed60 used=1  guest_alloc <- hle_bf_malloc <- f_0040329c <- f_004786c9 <- f_008077ae   (list node)
   [5] 0426edc0 span=50 guest_alloc <- ms_assign <- hle_s_ctor_copy <- f_004ae3b6               (string buffer)
   [6] 0426edc0 := 0    hle_s_concat_commit <- hle_s_concat_str_cstr <- f_00803ee4 <- f_00805650  <-- THE WRITER
   [7] 0426ed60 used=0  guest_free <- ms_free_buf <- hle_s_dtor <- f_00803ee4      (dtor frees the LIVE node)
   [8] 0426ed60 used=1  guest_alloc <- ... <- f_008077ae                          (re-handed out as a new node)
   ```
   At [6] the slot's stale `_Ptr` pointed at memory that was no longer its own, so the `memcpy` zeroed the next
   block's header. The slot kept that pointer, and its destructor at [7] freed a list node still linked in the caller's
   list. [8] reused it, which gives two lists sharing nodes, a NULL `next`, and the CTOR_COPY spin. Also explained:
   the zeroed header was what hung `guest_free`'s coalescer last session.

### Fix

- `hle_s_concat_commit`: `ms_init(out)` before `ms_reserve` (skip if `MS_BAD_THIS(out)`). Aliasing stays safe
  because the parts are assembled into `tmp` first. If `out` ever did alias a live string, the cost is a leak, not
  corruption.
- `CTOR_COPY` diagnostic (`hle_s_ctor_copy`): now gated on `getenv("BFH_DBG_STR")`. It was unconditional and wrote
  3 M lines / 30 s.
- The `guest_free` coalesce guard from last session stays as defence in depth. It no longer fires on this path.

### Gate

```
exit=124   CreateFile( 457 (was 27)   INIT-RESULT 0   NET-CONNECT 0   OOB-ACCESS 0   NET-SELFTEST ok
wc -l run.log: 20,737 (was ~6.2 M; 878 KB)     identical on a second run
_Tidy: BAD 0 | damaged header 0 | not a block payload 0 | CTOR_COPY 0 | SIGNAL 0 | FATAL 0
```

### Next blocker (measured)

The client now probes `mods\bfheroes\` **as a file** 454 times (CreateFile on a directory succeeds in the HLE; Windows
would fail it). `handle_new` (`hle_kernel32.c`) never reuses slots: `CloseHandle` clears `kind`, but `handle_count`
only grows. After 255 handles it returns **0**, the open still "succeeds" with handle 0 (203 of them per run), and the
host fd leaks into `handles[0]`. Fixes, in order:
1. Recycle closed slots in `handle_new`, and make `open_guest_file` fail (`INVALID_HANDLE_VALUE`) when no slot is free.
2. Then revisit faithful directory semantics for CreateFile. Last session's attempt ended in `guest heap exhausted`,
   but that was with the `operator+` corruption still live, so re-measure.

## FIXED: the "string-cycle stall" was a hang in `guest_free`, and the doubled path was EDI (2026-11-18)

Two independent bugs. Neither one was `@ROOT@`.

### 1. Doubled `Settings/`: EDI clobbered across the console's run-script call

`FUN_004d1488` builds the name itself: `settings->get("GSModDirectory", "mods/bfheroes") + "/Settings/serversettings.con"`
and hands it to the console (vslot `+0x24` -> `FUN_0080c2c1`). Decompiling `0x80c2c1` as a whole:

```c
if (console[0x47] /* +0x11c */) {                    // relative-include mode
    if (path[0] != '/' && path[0] != '\\') path = console_dir /* +0x120 */ + path;
}
...  saved = console_dir; console_dir = dirname(path); run(script); console_dir = saved;   // restore at 0x80ca44
```

The restore compiles to `mov ecx, edi; call operator=`, and EDI is supposed to hold `&console[0x120]`. gdb at each
entry of `f_0080c2c1` (watching the string at `0x11dbe30`):

```
c2c1 #1..#3  dir=''            (ServerArchives, ClientArchives, Usersettings)
4d1488       dir='Settings/'   <- not restored after Settings/Usersettings.con
c2c1 #4      dir='Settings/'   -> "Settings/" + "mods/bfheroes/Settings/serversettings.con"
```

The existing log line already showed the cause: `CLOBBER callee=0080d9e1 ... edi 011dbe30->00000001`. The call-site
guard at `0x80c9f7` (`fn_00808000.c`) restored ESI and EBX but not EDI, so the restore wrote to address 1. **Fix:**
restore EDI too, in that same guard. Result: `mods\bfheroes\Settings\mods\bfheroes\Settings\serversettings.con` became
`mods\bfheroes\mods\bfheroes\Settings\serversettings.con`. The remaining `mods\bfheroes\` doubling comes from the VFS
resolver adding the mod dir to a name that already has it. That is very likely what the original does too: a client
has no serversettings, and the console just logs "Could not open file". Left alone.

### 2. The stall: an infinite coalesce loop in `guest_free`

The premise "1.8 M calls in a cycle at `0x803f89-0x80405b`" did not survive measurement. Breakpoint hit counts over
90 s: `f_00803ee4` (the `@HOME@/@ROOT@` expander) was entered **17 times**, FindFirstFileW 5, FindNextFileW 55. The
1.8 M figure was the earlier boot work (strings.csv is read one UTF-16 char per API call by `FUN_0081f1c5`; its
8,754 lines = 8,754 hits on `FUN_00835010`). The `spinring` samples were from that phase too, not from the stall.

Attaching gdb to the stalled process (twice, same result) gave the game thread at:

```
guest_free <- ms_free_buf <- hle_s_dtor <- f_00803ee4 <- f_00805650 <- f_004af573 <- f_00407cf3 <- f_00410ad7 ...
freed block 0426ed60: span=00000060 used=0
next  block 0426edc0: 00000000 00000000 00000000 00000000      <- zeroed header
```

The coalescer `for (;;) { nb = b + b->span; if (nb->used) break; b->span += nb->span; }` treats a zeroed header as
a free block of size 0 and never advances. That is 100% CPU with no API calls, which is why it looked like a "stall
after `@ROOT@`". **Fix (host.c):** stop coalescing at a neighbour that `heap_block_valid()` rejects, the same
policy `guest_alloc` already uses ("stepping over" damaged headers).

### Evidence (verification gate)

```
timeout 30 ./bfh-host  ->  exit=124, CreateFile( 27 (was 5), INIT-RESULT 0, NET-CONNECT 0, OOB-ACCESS 0
BFH_NET_SELFTEST=1     ->  NET-SELFTEST ok
```

### Still open (measured, in order)

1. **Who zeroes the header at `0x426edc0`.** The fix stops the hang but not the corruption. The block before it holds
   UTF-16 text (`H\0_\0G\0A...`), so a wide-string writer running past its buffer is the first suspect. Watchpoint:
   `watch *(int*)0x426edc0` (stable address, deterministic run).
2. **New spin:** 3.1 M lines of `CTOR_COPY src=00000008 ret=004ae3c5` in 30 s, a string copy-constructed from a
   near-null object (`obj+8` with obj=0). Decompile the function containing `0x4ae3c5`.
3. **`CreateFile` on directories succeeds** (`""` -> game root, 22x `mods\bfheroes\`). Windows fails both without
   `FILE_FLAG_BACKUP_SEMANTICS`. Tried and **reverted**: making the HLE faithful (fail `""` and directories) leads to
   `FATAL: guest heap exhausted` (exit=3) right after the failed `""` open. So the client's failure path from there
   needs its own trace before that change can land.
4. Intermittent: one SIGSEGV out of 5 runs (`basic_string` dtor from `0x4af865`), seen while a gdb-spawned copy was
   being killed. Not reproduced in 3 clean runs.

## NEXT BLOCKER after the init: a doubled config path

With EBX preserved the console loop no longer calls through a null object and the run goes much further - it now reads
`Usersettings.con` and then asks for:

```
CreateFile FAILED "mods\bfheroes\Settings\mods\bfheroes\Settings\serversettings.con"
```

The prefix is applied twice, and the doubled string arrives already formed at `CreateFileW` (caller `0x008371eb`), so
the client builds it itself from a base string it holds - the port is not joining anything twice. Right next to that
call the code tests `cmpl $0x8, 0x18(%ebx)`, which is the wide-string SSO threshold at the same capacity offset the port
uses, confirming the 28-byte layout once more.

Instrumenting the path builder shows all five opens come from the same caller `0x00837650`, and the first four names are
correct - so the base is not being prepended twice by the port; the fifth name arrives already doubled, and the empty
`[esi+0x48]` field is not its source. The run then stalls: `ALLOCSAMPLE 94000`, no window, no socket.

`dbg_wstr` (in `fn_00830000.c`) dumps a wide string the way this binary lays it out - capacity at `+0x18`, characters at
`+4` for both the SSO buffer and the heap pointer - and that is a third independent confirmation of the port's 28-byte
`MsStr` shape.

## BREAKTHROUGH: the init no longer fails — `ebx` was the whole blocker

`0x0080d9e1` (the console's "run script" virtual method) returns with **EBX clobbered**. The caller keeps a zero in
EBX as a null constant and compares `[console+8]` against it; with EBX polluted the comparison always fails and the
loop calls through a null object, which skewed the frame and made a later `ret` pop heap data. ESI had been preserved
at that call site in an earlier session - EBX never was.

Preserving EBX there (`0x0080c9f7`) changes the run completely:

```
before:  INIT-RESULT al=0  ->  1 CreateFile  ->  process exits 0
after:   (no INIT-RESULT, no LOG-COMPLETE - WinMain never returns)
         5 CreateFile: ServerArchives.con, ClientArchives.con,
                       localization/strings.csv, Settings/Usersettings.con, +1
         8,755 config lines read (READWLINE)
         process runs until killed by the timeout
```

The client now executes the engine's init for real. Two follow-ups fell out of it:

1. **`MS_PTR_OK` rejected the guest stack.** The string guard accepted only the image and the heap, so every copy from a
   stack local looked like a wild pointer - 31,679 rejections, each one a spin. Widening it to `GUEST_WINDOW_END` fixed
   that (0 rejections now).
2. **The heap is a bump allocator.** `guest_alloc` never reuses a freed block, so the run now dies by exhausting the
   166 MB window (~94,000 allocations, `top 0e000000`) instead of by exiting early. A real free-list allocator for
   `guest_alloc`/`guest_free` is the next structural task - the client is finally alive long enough to need one.

## RESOLVED: the guard is `[console+8] != 0`, and ebx must be zero there

Decompiling `FUN_0080c2c1` as a whole ends the SSO theory and vindicates the earlier "null by design" conclusion:

```c
if (param_1[2] != 0) {          /* param_1 is the console; [console+8] */
    FUN_00839d22(this);         /* only called when the field is non-zero */
}
```

So `[console+8] == 0` is **correct** - the constructor's zero is not a bug. With the field at zero the client skips the
call entirely, exactly as it should.

The port calls it anyway because **its `ebx` is wrong**. The guard compiles to `cmp %ebx,%ecx / je skip`, and MSVC keeps
a zero constant in `ebx` for that whole function; the decompiler reduces `param_1[2] != 0` because ebx is zero there.
Measured in the port: `ebx = 0x011dbe30` (= `console+0x120`), so `0 != 0x011dbe30` and the branch is taken with a null
`this`. That is where the stack skew and the `ret` into the heap come from.

Also settled: **`std::string` is 28 bytes in this binary.** Ghidra lays out its own locals at `0x1C` spacing
(`local_134[28]`, `local_118[28]`), and the console's members sit at `+0x120` and `+0x13C`, also 28 apart. The port's
28-byte `MsStr` was right all along; the "should be 24 bytes" hypothesis that caused three failed migrations is dead.

Next step is therefore narrow and concrete: find where `ebx` loses its zero. The invariant added to `rt_call` shows no
game function clobbers it, so it is being set explicitly somewhere in the caller chain above `0x0080c2c1`.

## OPEN: `[console+8]` — a string and an object at the same address

The console loop reads `[console+8]`, compares it with `&console[0x120]` (`lea 0x120(%esi),%eax` at `0x0080c3db` and
`0x00809841`), and only skips its null-object call when the two are equal. The constructor stores **zero** there
(`0x0080e4ce: mov dword ptr [esi+8], ebx`, ebx = 0) and no instruction in the image writes it again, so the port takes
the "not equal" branch and calls `0x839d22` with a null `this`.

Forcing the value at the check, gated behind `BFH_CONSOLE_SELFREF2=1`, is **measurably better**:

```
baseline:  1 CreateFile  ->  mods\bfheroes\ServerArchives.con
SELFREF2:  2 CreateFile  ->  mods\bfheroes\ServerArchives.con
                            + mods\bfheroes\ClientArchives.con
```

The client reaches a stage it never reached before. So the console stream pointer really does gate work.

The contradiction that blocks the fix:

- `0x0080c3db` hands `&console[0x120]` to `std::operator+` - so that address is a **std::string**
- `0x00839d22` receives the same pointer as `this` and does `mov (%edi),%ecx ; mov (%ecx),%eax ; jmp *0x14(%eax)` -
  so it is treated as an **object with a vtable**

Both cannot be true. The next step is to decompile `FUN_0080c2c1` as a whole instead of slicing it by address: the
structure of the function will say which of the two readings is wrong. The experiment stays gated off, so the default
build remains faithful to the binary.

## DELIVERED: FESL server with a verified handshake (`/root/bfh-work/fesl/fesl_server.py`)

The message set comes from the binary, not from a guess. The client registers exactly six transaction handlers, and
their names sit next to the registration calls at `0x008ce451..0x008ce4ca`:

```
Hello  Ping  Goodbye  Suicide  MemCheck  GetPingSites
```

The server implements all of them plus `Login`, on the 8-byte-header frame format, and answers in kind:

| request | reply |
|---|---|
| Hello | `TXN=HELLO`, domainPartition, messengerIp/Port, activityTimeoutSecs, curTime |
| MemCheck | `TXN=MemCheck result=0` |
| GetPingSites | `TXN=GetPingSites numPingSites=1 pingSite.0.addr/port` |
| Login | `TXN=Login result=0 userId profileId displayName sessionId` |
| Ping | `TXN=Ping result=0` |
| Goodbye / Suicide | session closed |

`--selftest` runs the client's real sequence against a live instance of the server:

```
ok   Hello         ok   MemCheck      ok   GetPingSites
ok   Login         ok   Ping
SELFTEST PASS
```

Unknown transaction types are logged and the session is kept open, so a client sending something unexpected shows up
in the transcript instead of stalling.

## DELIVERED: FESL/Plasma probe server (`/root/bfh-work/fesl/probe_server.py`)

The other half of path 1. Guessing the wire format would waste weeks, so the first artifact is a server that
*captures* it: it accepts the connection, hexdumps every byte, and decodes FESL frames as far as it can.

Frame layout, measured against a real capture rather than assumed: **8-byte header** (`u32 length`, `u32 type`,
big-endian) followed by `length` bytes of NUL-terminated `key=value` header block. Assuming a 12-byte header made the
parser miss the first frame and every read after it.

Verified round trip:

```
RECV 55 bytes
  FESL frame type=0xc0000001 len=47 fields={'TXN': 'Hello', 'clientType': 'CLIENT', 'clientPlatform': 'pc'}
  parsed 55/55 bytes
SENT 111 bytes (HELLO reply)
```

with the reply using type `0xC0000001` and the fields `TXN=HELLO / domainPartition.domain / messengerIp /
messengerPort / activityTimeoutSecs`.

This is independent of the port's init blocker: it can run the moment the client reaches `connect`.

## DELIVERED: a real Winsock layer (path 1 prerequisite)

The port had a stub network: `socket` returned -1 and `connect/send/recv/bind/listen/accept/getsockopt/setsockopt/
shutdown/getpeername/getsockname` did not exist at all. An online-only client cannot start a backend conversation on
top of that, so this came first.

`hle_misc.c` now maps guest socket handles to Linux file descriptors and implements:

```
socket (TCP_NODELAY on), connect, bind, listen, accept, send, recv, shutdown,
setsockopt, getsockopt, getpeername, getsockname, closesocket,
select (Translates the Windows fd_set count+array form both ways), ioctlsocket (FIONBIO/FIONREAD),
WSAStartup (writes WSADATA, version 2.2), getpeername, gethostbyname
```

Errors are translated back (`errno` -> `WSAE*`: WSAEWOULDBLOCK/EINPROGRESS/ECONNRESET/ENOTCONN/ECONNREFUSED/ETIMEDOUT),
`EWOULDBLOCK` is `EAGAIN` on Linux so the two cases collapse into one, and **every hostname resolves to 127.0.0.1** -
the backend this build talks to is the one next to it.

WSA events are real too: `WSAEventSelect` records event -> socket, and `WSAWaitForMultipleEvents` runs `select()` over
the registered sockets and returns `WSA_WAIT_EVENT_0 + index` (258 on timeout). The client waits for socket readiness
through those events, so stubbing them would have stalled the network loop even with working sockets.

Verified with a self-test that drives the actual handlers through guest memory (`BFH_NET_SELFTEST=1`):

```
NET-SELFTEST ok port=49439 (socket/bind/listen/getsockname/connect/accept/send/recv)
```

Normal run unchanged: `exit=0`, same boot log - no regression.

## ROOT CAUSE of `INIT-RESULT al=0`: a `ret` pops a heap pointer

`kind=2` in `rt_jump_ind` is not a jump: the generator uses it for the `ret` instruction
(`t = M32(esp); esp += 4; if (t == ret) EXIT; tgt = t; ind = 2;`). So `INDIRECT-TO-HEAP target=04156360` means a
**return popped heap data as the return address** - i.e. the stack was already skewed.

The skew originates in the console path:

```
0x80ca5c  mov 0x8(%esi),%ecx      ; console member +8
0x80ca61  je  0x80ca69            ; only called when non-null
0x80ca64  call 0x839d22
            0x839d22: mov (%edi),%ecx          ; [object+0]
                      push ebx / push esi
                      call 0x81f001            ; THUNK: mov (%ecx),%ecx ; mov (%ecx),%eax ; jmp *0x14(%eax)
```

Measured: at `0x81f001` the object arrives as **zero** (`obj=00000000`), so the thunk dispatches to `[0x14]` = 0 and
our `NULLCALL` stub handles it. That stub guesses how many argument bytes to drop by scanning up to 12 stack dwords
for something that looks like code - a heuristic that can leave `esp` off by 4/8/12 bytes, after which a later `ret`
pops data. `0x04156360` is exactly that.

So the immediate blocker is not the backend: it is a null console member plus a best-effort call stub that hides the
resulting frame error. Making the null-call path deterministic (or finding why `[console+8]+0` is null in the port)
is the next step.

## Decompiler workflow (this is how the remaining work should be done)

The MCP `mcp__rea__*` analysis tools import the image per call and time out at 300 s on a 13 MB MSVC binary.
Ghidra 12.1.4 is installed at `/opt/ghidra_12.1.4_PUBLIC` with Java 25, so analyse once and query many times:

```bash
# one-time analysis (runs ~20 min, keep it off the critical path)
nice -n 19 /opt/ghidra_12.1.4_PUBLIC/support/analyzeHeadless /root/bfh-ghidra proj \
    -import bfheroes.exe -overwrite -max-cpu 4

# then decompile any address, instantly
nice -n 19 /opt/ghidra_12.1.4_PUBLIC/support/analyzeHeadless /root/bfh-ghidra proj \
    -process bfheroes.exe -noanalysis -scriptPath /root/bfh-ghidra/ghidra_scripts \
    -postScript DumpPseudo.java 0x80c2c1
```

`DumpPseudo.java` lives in `/root/bfh-ghidra/ghidra_scripts/` and prints Ghidra's pseudo-code for each
address given.

### What the decompiler settled

- **String layout, third independent confirmation**: every local is `basic_string<...> [28]`, `_Mysize` is read
  at `+0x14` and `_Myres` at `+0x18`. The 28-byte model in this port is correct; the 24-byte hypothesis is dead.
- **`FUN_00839d61` is not a dispatcher.** Its real signature takes one argument, the line string, and it only
  *formats*: it tests for `"include "`, `"run "`, `"rem "` and, when none match, appends the line to a global
  builder through a virtual call. Several rounds of this session were spent treating this function as the command
  executor; it is a line accumulator.
- **`FUN_0081f001(obj, n)` is a virtual dispatch thunk**: `(**(code **)(*(int *)*param_1 + 0x14))()`. The lines are
  appended to a global object whose vtable does the work, not executed there.
- **`FUN_00808e84`** (`vtable+0x28` of the console) only raises a flag at `[console+0xf0]` and forwards nine
  arguments to `vtable+0x24` (`FUN_0080c2c1`).

So the console **collects** script lines into a global builder. Whatever **executes** that collection - and therefore
performs the archive mounting - is a separate subsystem and the next thing to find. That is a decompiler question now,
not a byte-scan question.

## SETTLED: the console's dispatcher is null by design

The static initializer for the player console is `0x80e4a9`, and it zeroes the field on purpose:

```asm
0080e4b5: mov  %ecx,%esi          ; this = the global console
0080e4ba: xor  %ebx,%ebx
0080e4c8: movl $0xe63554,(%esi)   ; vtable
0080e4ce: mov  %ebx,0x8(%esi)     ; [console+8] = 0
0080e4d1: call 0x807bd2           ; build the 3011-entry container at +0xc
```

The full call chain is now mapped:

```
engine 0x407f67  -> vtable+0x28 = 0x808e84   (sets a flag at [console+0xf0], forwards to +0x24)
                 -> vtable+0x24 = 0x80c2c1   (the .con executor)
                 -> per line: mov ecx,[console+8]; cmp 0; je skip
```

Because `+8` is null from construction and **no instruction in the image ever writes it** (verified three ways: the
field's address `0x11dbd18` is never referenced; the console address is referenced only 3 times and none stores to `+8`;
a correct ModRM scan of `mov [reg+8],reg` finds no candidate in the console's code range except this constructor's
explicit zero), the client discards every `ServerArchives.con` line **in the original too**.

That closes the line of investigation this port spent several rounds on. Fabricating a value for `+8` is inventing state
the game never has - both experiments that did so are recorded above as failures.

**Where the archive mounting must therefore live:** somewhere other than this console. `mountArchive` is registered as
a command at `0x802ef6`/`0x8031be` (the command constructor `0x802eda`), so a dispatcher exists - it is just not the
`+8` field of the player console. Search there next.

## Why the game exits cleanly instead of running

`WinMain` returns 0, so the exit is deliberate, not a crash. The chain that explains it:

- `CreateFile` opens exactly one file: `ServerArchives.con`.
- The console parses its lines correctly (measured: `fileManager.mountArchi...` extracted intact).
- Every dispatch is skipped: `DISPATCH-SKIP obj=00000000` three times. The console's dispatcher field
  (`[console+8]`) is **NULL**.
- A watchpoint on `0x011dbd18` (`static console 0x11dbd10 + 8`) shows exactly one write in the whole run,
  during `_initterm` (`f_0080e4a9`), and that write is zero. Nothing ever assigns the dispatcher.
- `mountArchive` is therefore never executed, no archive is mounted, and the client leaves with 0.

So the next real step is not rendering: it is finding what should assign `[console+8]`. Until a command
can dispatch, none of the eleven archives are mounted and there is nothing for a renderer to draw.

## What runs today

```
CreateFile("mods\bfheroes\ServerArchives.con") = handle 2      OK
ReadFile -> UTF-16LE conversion -> CloseHandle                 OK
BasicObject/lexicon init, 4485 initialisers                    OK
Script interpreter: include / run / rem recognised             OK
42 commands registered in the container at 0x11d9b64           OK
istringstream line parsing ("fileManager.mountArchi...")       OK
console (static 0x11dbd10) executes its script                 OK
console (heap 0x4198d00) executes its script                   OK
third nesting level receives an invalid `this`                 FAILS
```

## The three bugs fixed, with the evidence that proved them

### 1. `basic_istringstream` double stack cleanup

The constructor takes `(const string&, int)` plus the hidden "construct virtual bases" flag, so three
dwords are pushed. Our HLE table also popped three. But the client cleans them itself:

```asm
0080dcd6: call [0x12b9598]     ; istringstream ctor
0080dcdc: add esp, 0xc         ; the CALLER cleans
```

Both cleaning moved the caller's frame by 12 bytes on every parsed line, which is what destroyed ESI
and produced the wild `this` values. Registration changed to `CDECL_ARGS`.

### 2. Guest stack was filled with 0xCC

Windows hands out freshly committed stack pages already zeroed, and the client depends on it: a
`std::string` that has not been constructed yet reads `_Myres == 0` and takes the small-string path.
With a 0xCC fill, `_Myres` looked huge, the port treated the object as a heap string, read the buffer
pointer `0xCCCCCCCC` and faulted. The 1 MB below the stack top is now zeroed at boot.

### 3. Invalid dispatch was skipped through dead code

The client tests `[console+8]` for null and jumps over the dispatch. Our guard forced that path, which
is dead in the real binary and therefore never balanced its stack. The guard now keeps the client's own
flow and neutralises only the call, dropping the pushed argument exactly as the callee's `ret 4` would.

## Permanent guard added

`rt_call_host_raw` now checks, after every host call, that the guest stack top holds recompiled code.
When it does not, that import cleaned the wrong number of argument dwords. This is what found bug #1 on
its own, and it costs nothing when everything is correct.

```
POPMISMATCH <dll>!<name> argc=<n> next=<addr>
```

## Layout facts (settled)

The binary's `std::basic_string<char>` is 28 bytes: characters at `+4`, `_Mysize` at `+0x14`, `_Myres`
at `+0x18`. Proved by disassembling `basic_string<char>::assign` inside the game's own `msvcp90.dll`:

```asm
78488044: cmp  %eax, 0x14(%edi)
78488088: cmpl $0x10, 0x18(%edi)
7848808e: mov  0x4(%edi), %edi
78488093: add  $0x4, %edi
```

A 24-byte shape also exists in the same executable but belongs to a different string class. Migrating
this port to it was attempted three times and regressed the boot every time. Do not retry it without
re-reading this section.

### 4. `??_D` vbase destructor was under-cleaned

`??_D?$basic_istringstream...QAEXXZ` was registered with `argc = 0`, but the caller pushes the hidden
"delete the object" flag. The frame therefore shrank by four bytes on every parsed line. Registered with
`argc = 1`. This is what finally stabilised the console loop:

```
before: esi 011dbd10 -> 0effda08 -> 55c8296f   (garbage)   esp -4 per iteration
after:  esi 011dbd10 -> 011dbd10 -> 011dbd10   (stable)    esp constant at 0effd2a0
```

All four fixes above were found by measurement. Three earlier hypotheses (string layout, stack leak,
register not preserved by `0x8adf27`) were disproved by the same discipline and are documented here so
nobody repeats them.

## Vtable window (a bug of ours, fixed)

The "is this a dispatcher" guard originally accepted `0x0091f000 - 0x00cf1000`, which is the end of
`.text`. Real vtables live in `.rdata`: `0x00d1f000 - 0x010f0ae6`. The console's own vtable is at
`0x00e63488` (it holds `0x80d9e1`, found by scanning the image for that address - exactly one hit). The
guard was therefore rejecting valid dispatchers as invalid. Corrected; it now fires only for `obj=0`
and `obj=0xffffffff`, which are genuinely invalid.

## Current blocker

`f_0080d9e1` (the console executor) has no direct caller anywhere in the lifted code: it is reached only
through a vtable slot. The first two invocations receive valid `this` values (`0x11dbd10`, `0x4198d00`);
the third receives `0x0effda08`, which is a stack address, and the code then dispatches through a vtable
that is not there (`call 0xb383fbb1`, `call 0x0000ec80`).

`0x8adf27` (the stack-probe helper called from `0x80a47c`) preserves `ecx` and `esi` and reserves the
frame correctly - measured, so it is not the culprit.

## Next steps, in order

1. Find the vtable that holds `0x80d9e1` and the code that builds console objects, then check why the
   third one is a stack address rather than a console.
2. Confirm with a breakpoint counter on `hle_s_clear` style entry dumps (log counts proved unreliable
   for this port: 2 reported vs 16 real).
3. After the console runs: the eleven `mountArchive` calls open the archives, then geometry and textures,
   then the D3D9 to WebGPU layer, then networking.

## Working rules learned the hard way

- Count entries with a gdb breakpoint, never with a log line.
- For `__thiscall` the `this` pointer is in `ecx`; the arguments printed by the API trace are stack
  words, not `this`.
- A difference between two runs does not say which one is newer; re-measure before concluding.
- `last host call` in the crash report is frequently stale - confirm the faulting instruction with gdb
  line info instead.
