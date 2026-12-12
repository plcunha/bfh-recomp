// 00712d40 FUN_00712d40 [[00712d40, 00712d47]]

int __fastcall FUN_00712d40(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x4c) = *(int *)(param_1 + 0x4c) + -1;
  iVar1 = *(int *)(param_1 + 0x4c);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -0x10) + 0x38))(1);
  }
  return iVar1;
}


