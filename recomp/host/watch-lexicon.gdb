set pagination off
set confirm off
set breakpoint pending on
watch *(int*)0x11d99f8
commands
silent
printf "\n=== WRITE value=" 
printf "%08x", *(unsigned int*)0x11d99f8
printf " at pc=%p\n", $pc
bt 6
continue
end
run
echo \n=== PROGRAM ENDED ===\n
