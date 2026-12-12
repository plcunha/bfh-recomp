// 006a7b0c FUN_006a7b0c [[006a7b0c, 006a7b35]]

undefined4 __thiscall FUN_006a7b0c(int param_1,int param_2)

{
  char cVar1;
  undefined4 uVar2;
  
  cVar1 = FUN_006a6efd(param_2);
  if (cVar1 == '\0') {
    uVar2 = 0;
  }
  else {
    uVar2 = *(undefined4 *)(*(int *)(param_1 + 0xd8) + param_2 * 4);
  }
  return uVar2;
}


