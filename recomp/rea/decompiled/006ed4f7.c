// 006ed4f7 FUN_006ed4f7 [[006ed4f7, 006ed510]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_006ed4f7(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x1c) == 0) {
    return (float10)_DAT_00d2b170;
  }
                    /* WARNING: Could not recover jumptable at 0x006ed50b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x1c) + 0xc4))();
  return fVar1;
}


