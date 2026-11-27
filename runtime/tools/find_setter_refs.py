import struct
# find references to 0x4f5290 in .text (direct call e8 rel32 or push/lea)
exe = "/root/bfh-work/poc/game/bfheroes.exe"
data = open(exe,"rb").read()
# PE: .text file offset 0x400, VA 0x401000, size 0x91d9af
TEXT_VA = 0x401000
TEXT_FOFF = 0x400
TEXT_SZ = 0x91d9af
text = data[TEXT_FOFF:TEXT_FOFF+TEXT_SZ]

target = 0x4f5290
hits = []
# direct call rel32: e8 XX XX XX XX where next_ip + rel32 = target
for i in range(len(text)-5):
    if text[i] == 0xe8:
        rel = struct.unpack("<i", text[i+1:i+5])[0]
        # instruction is at VA TEXT_VA+i, call target = VA + i + 5 + rel
        va = TEXT_VA + i
        nxt = va + 5
        if (nxt + rel) & 0xffffffff == target:
            hits.append(("call", hex(va), "next=0x%x rel=%d" % (nxt, rel)))
# push imm32: 68 90 52 4f 00
for i in range(len(text)-5):
    if text[i] == 0x68:
        imm = struct.unpack("<I", text[i+1:i+5])[0]
        if imm == target:
            hits.append(("push", hex(TEXT_VA+i), ""))
# lea/mov imm32: 8d/8b ... 90 52 4f 00 anywhere
pat = struct.pack("<I", target)
idx = 0
while True:
    idx = text.find(pat, idx)
    if idx < 0: break
    hits.append(("imm32ref", hex(TEXT_VA+idx), "ctx=" + text[idx-3:idx].hex()))
    idx += 1

print("=== refs to 0x4f5290 (setLocalPlayer) in .text ===")
for h in hits:
    print(h)
print("total:", len(hits))

# Also check the whole file for the imm32
print("\n=== imm32 0x4f5290 anywhere in file ===")
allidx = 0
cnt = 0
while True:
    allidx = data.find(pat, allidx)
    if allidx < 0: break
    # map to VA if in text
    if TEXT_FOFF <= allidx < TEXT_FOFF+TEXT_SZ:
        print("text off 0x%x -> VA 0x%x" % (allidx, TEXT_VA + (allidx-TEXT_FOFF)))
    else:
        print("file off 0x%x (not .text)" % allidx)
    cnt += 1
    allidx += 1
print("total file refs:", cnt)
