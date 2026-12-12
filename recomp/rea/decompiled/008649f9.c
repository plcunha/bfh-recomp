// 008649f9 FUN_008649f9 [[008649f9, 00864a22]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_008649f9(int param_1)

{
  double dVar1;
  
  _DAT_011e2400 = _DAT_011e2400 + param_1;
  dVar1 = (double)_DAT_011e2400;
  if (_DAT_011e2400 < 0) {
    dVar1 = dVar1 + _DAT_00d2b188;
  }
  _DAT_011e23f8 = dVar1 * _DAT_01131c40;
  return;
}


