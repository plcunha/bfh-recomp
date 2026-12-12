// 006ee55b FUN_006ee55b [[006ee55b, 006ee56e]]

float10 __fastcall FUN_006ee55b(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee566. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x2c) + 0xb8))();
    return fVar1;
  }
  return (float10)0;
}


