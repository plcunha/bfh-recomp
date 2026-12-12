// 007123a5 FUN_007123a5 [[007123a5, 007123ac]]

int __fastcall FUN_007123a5(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x4c) = *(int *)(param_1 + 0x4c) + -1;
  iVar1 = *(int *)(param_1 + 0x4c);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -0x10) + 0x38))(1);
  }
  return iVar1;
}


