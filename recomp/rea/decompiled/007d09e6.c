// 007d09e6 FUN_007d09e6 [[007d09e6, 007d0a11]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __fastcall FUN_007d09e6(int param_1)

{
  if (*(char *)(param_1 + 0xc) == '\0') {
    if (*(int *)(param_1 + 0x68) < 0) {
      return *(int *)(param_1 + 0x68);
    }
  }
  else {
    if (*_DAT_0112e28c == 1) {
      return *(int *)(param_1 + 100);
    }
    if (*_DAT_0112e288 != 1) {
      return *(int *)(param_1 + 0x68);
    }
  }
  return 0;
}


