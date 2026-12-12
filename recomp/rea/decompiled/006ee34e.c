// 006ee34e FUN_006ee34e [[006ee34e, 006ee361]]

float10 __fastcall FUN_006ee34e(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee359. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x1c) + 0xc0))();
    return fVar1;
  }
  return (float10)1;
}


