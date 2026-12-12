set pagination off
set confirm off
watch *(unsigned int*)0x0effd2c4
commands
silent
printf "WRITE stream+8 (%08x) = %08x  pc=%p\n", 0x0effd2c4, *(unsigned int*)0x0effd2c4, $pc
bt 4
continue
end
run
echo \n=== END ===\n
