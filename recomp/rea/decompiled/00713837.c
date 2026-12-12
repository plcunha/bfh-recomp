// 00713837 FUN_00713837 [[00713837, 0071383e]]

int __fastcall FUN_00713837(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x20) = *(int *)(param_1 + 0x20) + -1;
  iVar1 = *(int *)(param_1 + 0x20);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -0x10) + 0x38))(1);
  }
  return iVar1;
}


