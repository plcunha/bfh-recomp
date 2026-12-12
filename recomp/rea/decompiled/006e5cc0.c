// 006e5cc0 FUN_006e5cc0 [[006e5cc0, 006e5cd0]]

float10 __fastcall FUN_006e5cc0(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5ccb. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x1c) + 0x30))();
    return fVar1;
  }
  return (float10)0;
}


