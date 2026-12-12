// 006e5e51 FUN_006e5e51 [[006e5e51, 006e5e61]]

float10 __fastcall FUN_006e5e51(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e5c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x18) + 0x3c))();
    return fVar1;
  }
  return (float10)0;
}


