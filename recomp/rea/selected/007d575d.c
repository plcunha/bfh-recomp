// 007d575d FUN_007d575d [[007d575d, 007d589a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __thiscall FUN_007d575d(undefined4 param_1,undefined4 param_2,float param_3)

{
  float fVar1;
  float fVar2;
  float fVar3;
  float10 fVar4;
  float fStack_8;
  
  FUN_0048f7f6();
  fVar4 = (float10)_CIsqrt();
  fVar1 = (float)fVar4;
  fVar4 = (float10)0;
  if (fVar4 != (float10)fVar1) {
    FUN_004128d2(param_1);
    FUN_004f8266(fVar1);
    fVar4 = (float10)FUN_0048f7d2(param_2);
    fStack_8 = (float)fVar4;
    fVar2 = 0.0;
    if (fStack_8 != 0.0) {
      if (1.0 < fStack_8) {
        fStack_8 = 1.0;
      }
      if (fStack_8 < _DAT_00d2b170) {
        fStack_8 = _DAT_00d2b170;
      }
      fVar4 = (float10)FUN_00658d67(fStack_8);
      fVar2 = _DAT_0112e680 * (float)fVar4;
      if (_DAT_00e0337c <= ABS(fVar2)) {
        fVar2 = 0.0;
      }
      else {
        if (0.0 < fVar2 == (fVar2 == 0.0)) {
          fVar3 = (float)_DAT_00e57708 + fVar2;
        }
        else {
          fVar3 = (float)_DAT_00e57708 - fVar2;
        }
        fVar2 = (fVar3 * fVar2) / (float)_DAT_00e57700;
      }
    }
    fVar4 = (float10)FUN_0048f7d2(param_2);
    fVar4 = (float10)((float)(fVar4 * (float10)_DAT_00d51240 +
                             (float10)(fVar2 * (float)_DAT_00d51238)) * fVar1 * fVar1 * param_3 *
                     (float)_DAT_00e576f8);
  }
  return fVar4;
}


