// 006f2b78 FUN_006f2b78 [[006f2b78, 006f2b82]]

int __fastcall FUN_006f2b78(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 8);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x1c4) + 0x14))(1);
  }
  return iVar2;
}


