// 006e5e95 FUN_006e5e95 [[006e5e95, 006e5ea5]]

float10 __fastcall FUN_006e5e95(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5ea0. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x18) + 0x50))();
    return fVar1;
  }
  return (float10)0;
}


