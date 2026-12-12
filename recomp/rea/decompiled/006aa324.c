// 006aa324 FUN_006aa324 [[006aa324, 006aa378]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006aa324(int param_1,float param_2,float param_3)

{
  float *pfVar1;
  float10 fVar2;
  
  fVar2 = (float10)FUN_006a8934();
  pfVar1 = _DAT_0111e3c8;
  *(float *)(param_1 + 0x120) =
       (float)fVar2 * param_2 * *_DAT_0111e3c4 + *(float *)(param_1 + 0x120);
  *(float *)(param_1 + 0x118) = (float)fVar2 * param_3 * *pfVar1 + *(float *)(param_1 + 0x118);
  FUN_006a8e56();
  return;
}


