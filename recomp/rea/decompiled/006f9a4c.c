// 006f9a4c FUN_006f9a4c [[006f9a4c, 006f9a53]]

int __fastcall FUN_006f9a4c(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x2a0);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -8) + 0x14))(1);
  }
  return iVar2;
}


