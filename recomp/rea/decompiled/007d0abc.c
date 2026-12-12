// 007d0abc FUN_007d0abc [[007d0abc, 007d0ad0]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined * __fastcall FUN_007d0abc(int param_1)

{
  if (0 < *(int *)(param_1 + 0x9c)) {
    return (undefined *)(param_1 + 0x90);
  }
  if ((_DAT_011df058 & 1) == 0) {
    _DAT_011df058 = _DAT_011df058 | 1;
    _DAT_011df04c = 0;
    _DAT_011df050 = 0;
    _DAT_011df054 = 0;
  }
  return &DAT_011df04c;
}


