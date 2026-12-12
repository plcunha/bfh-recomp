// 006ee1c6 FUN_006ee1c6 [[006ee1c6, 006ee1d9]]

float10 __fastcall FUN_006ee1c6(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee1d1. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x24) + 0xe0))();
    return fVar1;
  }
  return (float10)0;
}


