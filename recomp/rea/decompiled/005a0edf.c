// 005a0edf FUN_005a0edf [[005a0edf, 005a0ef4]]

int __fastcall FUN_005a0edf(int *param_1)

{
  int iVar1;
  
  param_1[0x15] = param_1[0x15] + -1;
  iVar1 = param_1[0x15];
  if (iVar1 == 0) {
    (**(code **)(*param_1 + 0x10))(1);
  }
  return iVar1;
}


