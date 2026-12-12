// 007080b5 FUN_007080b5 [[007080b5, 007080ca]]

int __fastcall FUN_007080b5(int *param_1)

{
  int iVar1;
  
  param_1[1] = param_1[1] + -1;
  iVar1 = param_1[1];
  if (iVar1 == 0) {
    (**(code **)(*param_1 + 0x38))(1);
  }
  return iVar1;
}


