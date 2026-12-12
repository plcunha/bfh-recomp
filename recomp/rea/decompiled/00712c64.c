// 00712c64 FUN_00712c64 [[00712c64, 00712c79]]

int __fastcall FUN_00712c64(int *param_1)

{
  int iVar1;
  
  param_1[0x17] = param_1[0x17] + -1;
  iVar1 = param_1[0x17];
  if (iVar1 == 0) {
    (**(code **)(*param_1 + 0x38))(1);
  }
  return iVar1;
}


