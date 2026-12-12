// 006e59c4 FUN_006e59c4 [[006e59c4, 006e5a34]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_006e59c4(undefined4 *param_1)

{
  float fVar1;
  float10 fVar2;
  
  if (*(char *)(param_1 + 3) == '\0') {
    fVar2 = (float10)FUN_006e594d(*param_1,param_1[1],param_1[2]);
  }
  else {
    fVar2 = (float10)FUN_00465d2c();
    fVar1 = _DAT_00d2b170;
    if ((float10)_DAT_00d2b088 < fVar2) {
      fVar1 = 1.0;
    }
    fVar2 = (float10)FUN_006e594d(*param_1,param_1[1],param_1[2]);
    fVar2 = (float10)(float)(fVar2 * (float10)fVar1);
  }
  return fVar2;
}


