// 0070c8e2 FUN_0070c8e2 [[0070c8e2, 0070c8e9]]

int __fastcall FUN_0070c8e2(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 100) = *(int *)(param_1 + 100) + -1;
  iVar1 = *(int *)(param_1 + 100);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -4) + 0x30))(1);
  }
  return iVar1;
}


