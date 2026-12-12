// 006e5e73 FUN_006e5e73 [[006e5e73, 006e5e83]]

float10 __fastcall FUN_006e5e73(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e7e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x18) + 0x44))();
    return fVar1;
  }
  return (float10)0;
}


