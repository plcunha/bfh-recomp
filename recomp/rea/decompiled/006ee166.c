// 006ee166 FUN_006ee166 [[006ee166, 006ee179]]

float10 __fastcall FUN_006ee166(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x28) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee171. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x28) + 0x98))();
    return fVar1;
  }
  return (float10)0;
}


