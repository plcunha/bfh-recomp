// 00712441 FUN_00712441 [[00712441, 00712448]]

int __fastcall FUN_00712441(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 4) = *(int *)(param_1 + 4) + -1;
  iVar1 = *(int *)(param_1 + 4);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -4) + 0x30))(1);
  }
  return iVar1;
}


