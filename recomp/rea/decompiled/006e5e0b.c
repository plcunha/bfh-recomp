// 006e5e0b FUN_006e5e0b [[006e5e0b, 006e5e1d]]

float10 __fastcall FUN_006e5e0b(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e16. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x14) + 0x48))();
    return fVar1;
  }
  return (float10)0;
}


