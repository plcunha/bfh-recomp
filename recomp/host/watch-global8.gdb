set pagination off
set confirm off
watch *(unsigned int*)0x011dbd18
commands
silent
printf "WRITE [011dbd18] = %08x  pc=%p\n", *(unsigned int*)0x011dbd18, $pc
bt 5
continue
end
run
echo \n=== END ===\n
