// 00735f95 FUN_00735f95 [[00735f95, 00735f9c]]

int __fastcall FUN_00735f95(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x14) = *(int *)(param_1 + 0x14) + -1;
  iVar1 = *(int *)(param_1 + 0x14);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -0x40) + 0x10))(1);
  }
  return iVar1;
}


