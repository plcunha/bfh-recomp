set pagination off
set confirm off
set $n = 0
break f_00839d61
commands
silent
set $n = $n + 1
if $n > 24
  disable 1
else
  printf "CALL f_00839d61 #%d ecx=%08x\n", $n, c->r[1].d
  bt 4
end
continue
end
run
echo \n=== END ===\n
