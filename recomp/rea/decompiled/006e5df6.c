// 006e5df6 FUN_006e5df6 [[006e5df6, 006e5e0a]]

float10 __fastcall FUN_006e5df6(int param_1)

{
  float10 fVar1;
  
  if (*(int **)(param_1 + -0x148) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e02. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + -0x148) + 0x144))();
    return fVar1;
  }
  return (float10)0;
}


