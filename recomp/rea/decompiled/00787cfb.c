// 00787cfb FUN_00787cfb [[00787cfb, 00787d1b]]

undefined4 __fastcall FUN_00787cfb(int *param_1)

{
  int iVar1;
  
  iVar1 = (**(code **)(*param_1 + 0x10c))();
  if (-1 < iVar1) {
    if (iVar1 < 3) {
      return 0;
    }
    if (iVar1 < 6) {
      return 1;
    }
  }
  return 2;
}


