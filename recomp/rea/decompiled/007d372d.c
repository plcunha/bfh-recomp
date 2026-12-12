// 007d372d FUN_007d372d [[007d372d, 007d379d]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d372d(int param_1,undefined4 param_2)

{
  float fVar1;
  float *pfVar2;
  float10 fVar3;
  
  if ((*(char *)(param_1 + 0xc) != '\0') && (*(int *)(*(int *)(param_1 + 0x10) + 0x34) == 0)) {
    FUN_004128d2(param_2);
    FUN_006d1dd6(_DAT_00e537d8);
    pfVar2 = _DAT_0112e410;
    fVar1 = *_DAT_0112e410;
    fVar3 = (float10)FUN_0048f7f6();
    if ((float10)(fVar1 * fVar1) < fVar3) {
      FUN_00727671(*pfVar2);
    }
  }
  return;
}


