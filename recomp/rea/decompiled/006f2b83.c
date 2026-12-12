// 006f2b83 FUN_006f2b83 [[006f2b83, 006f2b8d]]

int __fastcall FUN_006f2b83(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x1c8) + 0x14))(1);
  }
  return iVar2;
}


