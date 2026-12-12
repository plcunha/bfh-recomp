// 006edc52 FUN_006edc52 [[006edc52, 006edc65]]

float10 __fastcall FUN_006edc52(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edc5d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x24) + 0xc4))();
    return fVar1;
  }
  return (float10)0;
}


