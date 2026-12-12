// 007d3b16 thunk_FUN_007d0d2a [[007d3b16, 007d3b1a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall thunk_FUN_007d0d2a(int param_1,undefined4 param_2)

{
  float fVar1;
  float *pfVar2;
  float10 fVar3;
  
  if (*(char *)(param_1 + 0xc) != '\0') {
    FUN_00487dee(param_2);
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


