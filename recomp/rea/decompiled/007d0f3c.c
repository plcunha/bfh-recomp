// 007d0f3c FUN_007d0f3c [[007d0f3c, 007d0fa1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d0f3c(int param_1,undefined4 param_2)

{
  float fVar1;
  float *pfVar2;
  float10 fVar3;
  
  if (*(char *)(param_1 + 0xc) != '\0') {
    FUN_004128d2(param_2);
    *(undefined4 *)(param_1 + 0x9c) = *_DAT_0112e298;
    pfVar2 = _DAT_0112e29c;
    fVar1 = *_DAT_0112e29c;
    fVar3 = (float10)FUN_0048f7f6();
    if ((float10)(fVar1 * fVar1) < fVar3) {
      FUN_00727671(*pfVar2);
    }
  }
  return;
}


