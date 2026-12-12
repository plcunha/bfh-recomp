// 006ee152 FUN_006ee152 [[006ee152, 006ee165]]

float10 __fastcall FUN_006ee152(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x28) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee15d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x28) + 0x94))();
    return fVar1;
  }
  return (float10)0;
}


