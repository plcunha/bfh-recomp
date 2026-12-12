// 006edc3e FUN_006edc3e [[006edc3e, 006edc51]]

float10 __fastcall FUN_006edc3e(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edc49. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x24) + 0xb8))();
    return fVar1;
  }
  return (float10)0;
}


