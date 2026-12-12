
import sys
tsv, out = sys.argv[1], sys.argv[2]
entries = []
for ln in open(tsv):
    if ln.startswith('#') or not ln.strip(): continue
    e = int(ln.split()[0], 16)
    entries.append(e)
with open(out, 'w') as f:
    f.write('#include "rt.h"\n\n')
    for e in entries:
        f.write(f"void f_{e:08x}(CPU*, uint32_t, uint32_t);\n")
    f.write("\ntypedef struct { uint32_t entry; RtFn fn; } TestEntry;\n")
    f.write(f"const TestEntry test_entries[] = {{\n")
    for e in entries:
        f.write(f"  {{0x{e:08x}u, f_{e:08x}}},\n")
    f.write("};\n")
    f.write(f"const uint32_t test_entry_count = {len(entries)};\n")
print(len(entries), "entries")
