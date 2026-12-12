// 006f9a98 FUN_006f9a98 [[006f9a98, 006f9aa2]]

int __fastcall FUN_006f9a98(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x2a4) + 0x14))(1);
  }
  return iVar2;
}


