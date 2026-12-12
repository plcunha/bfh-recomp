// 007d1acd FUN_007d1acd [[007d1acd, 007d1ae1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined * __fastcall FUN_007d1acd(int param_1)

{
  if (*(int *)(*(int *)(param_1 + 0x10) + 0x34) != 0) {
    if ((_DAT_011df058 & 1) == 0) {
      _DAT_011df058 = _DAT_011df058 | 1;
      _DAT_011df04c = 0;
      _DAT_011df050 = 0;
      _DAT_011df054 = 0;
    }
    return &DAT_011df04c;
  }
  return (undefined *)(param_1 + 0xbc);
}


