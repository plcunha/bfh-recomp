// 006ee326 FUN_006ee326 [[006ee326, 006ee339]]

float10 __fastcall FUN_006ee326(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x30) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee331. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x30) + 0xa8))();
    return fVar1;
  }
  return (float10)0;
}


