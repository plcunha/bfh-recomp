// 007d097f FUN_007d097f [[007d097f, 007d09aa]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

bool __fastcall FUN_007d097f(int param_1)

{
  bool bVar1;
  
  if (*(char *)(param_1 + 0xc) == '\0') {
    return true;
  }
  bVar1 = true;
  if (*_DAT_0112e28c == 1) {
    return false;
  }
  if (*_DAT_0112e288 != 1) {
    bVar1 = *(int *)(param_1 + 0x68) < 1;
  }
  return bVar1;
}


