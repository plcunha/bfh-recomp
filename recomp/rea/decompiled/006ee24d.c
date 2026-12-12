// 006ee24d FUN_006ee24d [[006ee24d, 006ee260]]

float10 __fastcall FUN_006ee24d(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x30) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee258. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x30) + 0xa0))();
    return fVar1;
  }
  return (float10)0;
}


