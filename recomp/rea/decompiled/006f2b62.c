// 006f2b62 FUN_006f2b62 [[006f2b62, 006f2b6c]]

int __fastcall FUN_006f2b62(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0xc);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x1c0) + 0x14))(1);
  }
  return iVar2;
}


