import struct, sys

path = sys.argv[1]
vas = [int(x, 16) for x in sys.argv[2:]]
d = open(path, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]
opt = pe + 24
base = struct.unpack_from('<I', d, opt + 28)[0]
sec = opt + struct.unpack_from('<H', d, pe + 20)[0]
secs = []
for i in range(nsec):
    o = sec + i * 40
    name = d[o:o + 8].rstrip(b'\0').decode()
    vs, va, rs, ra = struct.unpack_from('<IIII', d, o + 8)
    secs.append((name, base + va, rs, ra, vs))
print('base=0x%x' % base, [(n, hex(v), rs, ra) for n, v, rs, ra, vs in secs])

def off(va):
    for n, v, rs, ra, vs in secs:
        if v <= va < v + max(rs, vs):
            return ra + (va - v)
    return None

for va in vas:
    o = off(va)
    if o is None:
        print(hex(va), 'unmapped'); continue
    raw = d[o:o + 120]
    # try ascii
    a = raw.split(b'\0')[0]
    try:
        w = raw[:len(raw) // 2 * 2].decode('utf-16-le', 'ignore').split('\0')[0]
    except Exception:
        w = ''
    print(hex(va), 'ascii=%r' % a[:80], 'utf16=%r' % w[:80])
