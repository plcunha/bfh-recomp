set pagination off
set confirm off
set $n = 0
break f_0080d9e1
commands
silent
set $n = $n + 1
printf "CALL f_0080d9e1 #%d ecx=%08x  field8=%08x\n", $n, c->r[1].d, *(unsigned int *)(c->r[1].d + 8)
continue
end
run
echo \n=== END ===\n
