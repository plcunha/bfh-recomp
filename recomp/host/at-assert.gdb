set pagination off
set confirm off
break *0x408170
run
printf "\n=== AT ASSERT ===\n"
printf "eax=%08x al=%d\n", $eax, ($eax & 0xff)
printf "lexicon_slot[0x11d99f8]=%08x\n", *(unsigned int*)0x11d99f8
printf "gsdedicated[0x1174d99]=%02x\n", *(unsigned char*)0x1174d99
printf "security_cookie[0x1135bd0]=%08x\n", *(unsigned int*)0x1135bd0
bt 8
