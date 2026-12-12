// 007d43c6 FUN_007d43c6 [[007d43c6, 007d4433]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d43c6(int param_1,int param_2)

{
  float fVar1;
  float *pfVar2;
  float10 fVar3;
  
  if (*(char *)(param_1 + 0xc) != '\0') {
    *(float *)(param_1 + 0xbc) = *(float *)(param_2 + 4) + *(float *)(param_1 + 0xbc);
    FUN_006d1dd6(_DAT_00e537d8);
    pfVar2 = _DAT_0112e4bc;
    fVar1 = *_DAT_0112e4bc;
    fVar3 = (float10)FUN_0048f7f6();
    if ((float10)(fVar1 * fVar1) < fVar3) {
      FUN_00727671(*pfVar2);
    }
  }
  return;
}


