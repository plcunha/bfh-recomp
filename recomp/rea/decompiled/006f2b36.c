// 006f2b36 FUN_006f2b36 [[006f2b36, 006f2b40]]

int __fastcall FUN_006f2b36(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x34);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x198) + 0x14))(1);
  }
  return iVar2;
}


