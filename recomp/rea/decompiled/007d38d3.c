// 007d38d3 thunk_FUN_007d0ed7 [[007d38d3, 007d38d7]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall thunk_FUN_007d0ed7(int param_1,undefined4 param_2)

{
  float fVar1;
  float *pfVar2;
  float10 fVar3;
  
  if (*(char *)(param_1 + 0xc) != '\0') {
    FUN_004128d2(param_2);
    FUN_006d1dd6(_DAT_00e537d8);
    pfVar2 = _DAT_0112e29c;
    fVar1 = *_DAT_0112e29c;
    fVar3 = (float10)FUN_0048f7f6();
    if ((float10)(fVar1 * fVar1) < fVar3) {
      FUN_00727671(*pfVar2);
    }
  }
  return;
}


