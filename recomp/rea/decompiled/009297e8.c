// 009297e8 FUN_009297e8 [[009297e8, 00929815]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_009297e8(int *param_1)

{
  if (param_1[0x14] != 0) {
    if (_DAT_011d6a30 != (int *)0x0) {
      (**(code **)(*_DAT_011d6a30 + 0x18))(param_1);
    }
    (**(code **)(*param_1 + 0x4c))(_DAT_00e53a7c,0);
  }
  return;
}


