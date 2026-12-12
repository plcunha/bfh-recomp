// 006e5caf FUN_006e5caf [[006e5caf, 006e5cbf]]

float10 __fastcall FUN_006e5caf(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5cba. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x1c) + 0x2c))();
    return fVar1;
  }
  return (float10)0;
}


