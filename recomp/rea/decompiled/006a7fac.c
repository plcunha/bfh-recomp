// 006a7fac FUN_006a7fac [[006a7fac, 006a7ff6]]

void __thiscall FUN_006a7fac(int param_1,char param_2)

{
  int *piVar1;
  int iVar2;
  
  if (param_2 != '\0') {
    iVar2 = *(int *)(param_1 + 0x9c);
    if (iVar2 == 0) {
      iVar2 = 0;
    }
    else {
      iVar2 = *(int *)(iVar2 + 4);
    }
    if (iVar2 != 0) {
      iVar2 = *(int *)(param_1 + 0x9c);
      if (iVar2 == 0) {
        piVar1 = (int *)0x0;
      }
      else {
        piVar1 = *(int **)(iVar2 + 4);
      }
      (**(code **)(*piVar1 + 0x100))(1,0,0);
    }
  }
  *(char *)(param_1 + 0x23a) = param_2;
  return;
}


