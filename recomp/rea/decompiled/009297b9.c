// 009297b9 FUN_009297b9 [[009297b9, 009297e7]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_009297b9(int *param_1)

{
  if (param_1[0x13] != 0) {
    if (_DAT_011d6a2c != (int *)0x0) {
      (**(code **)(*_DAT_011d6a2c + 0x18))(param_1[0x13]);
    }
    (**(code **)(*param_1 + 0x4c))(_DAT_00e53a60,0);
  }
  return;
}


