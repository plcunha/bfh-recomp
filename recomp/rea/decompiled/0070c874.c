// 0070c874 FUN_0070c874 [[0070c874, 0070c889]]

int __fastcall FUN_0070c874(int *param_1)

{
  int iVar1;
  
  param_1[0x1a] = param_1[0x1a] + -1;
  iVar1 = param_1[0x1a];
  if (iVar1 == 0) {
    (**(code **)(*param_1 + 0x30))(1);
  }
  return iVar1;
}


