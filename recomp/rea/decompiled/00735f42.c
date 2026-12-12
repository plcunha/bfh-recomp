// 00735f42 FUN_00735f42 [[00735f42, 00735f57]]

int __fastcall FUN_00735f42(int *param_1)

{
  int iVar1;
  
  param_1[0x15] = param_1[0x15] + -1;
  iVar1 = param_1[0x15];
  if (iVar1 == 0) {
    (**(code **)(*param_1 + 0x10))(1);
  }
  return iVar1;
}


