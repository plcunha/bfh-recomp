// 006e5e62 FUN_006e5e62 [[006e5e62, 006e5e72]]

float10 __fastcall FUN_006e5e62(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e6d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x18) + 0x40))();
    return fVar1;
  }
  return (float10)0;
}


