// 006ee261 FUN_006ee261 [[006ee261, 006ee274]]

float10 __fastcall FUN_006ee261(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x30) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee26c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x30) + 0xa4))();
    return fVar1;
  }
  return (float10)0;
}


