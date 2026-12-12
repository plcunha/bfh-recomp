// 007d3140 FUN_007d3140 [[007d3140, 007d3251]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_007d3140(int *param_1,float param_2)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  float10 fVar4;
  
  if ((param_1[0x50] == 0) || (param_2 <= _DAT_00d2b174)) {
    uVar2 = (**(code **)(*param_1 + 0x34))();
  }
  else {
    iVar3 = param_1[0x52];
    fVar4 = (float10)FUN_007d1a33(param_2 / (float)_DAT_00d784c8);
    iVar1 = FUN_008ae610();
    if (0xe < iVar1) {
      iVar1 = 0xe;
    }
    iVar3 = iVar3 - iVar1;
    if (((iVar3 < 0) && (iVar3 = iVar3 + 0x10, iVar3 < 0)) || (0xf < iVar3)) {
      iVar3 = 0xf;
    }
    iVar1 = iVar3 + -1;
    if (iVar1 < 0) {
      iVar1 = 0xf;
    }
    FUN_0084f8bb(iVar1 * 0x10 + param_1[0x51],iVar3 * 0x10 + param_1[0x51],
                 (float)((float10)1 - fVar4));
    if ((_DAT_011d8f20 & 1) == 0) {
      _DAT_011d8f20 = _DAT_011d8f20 | 1;
      FUN_00469c37();
    }
    FUN_0084f7ab(0x11d8ee0);
    FUN_00488a41(iVar1 * 0xc + param_1[0x50],iVar3 * 0xc + param_1[0x50],(float)((float10)1 - fVar4)
                );
    uVar2 = 0x11d8ee0;
  }
  return uVar2;
}


