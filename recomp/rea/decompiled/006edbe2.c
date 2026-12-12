// 006edbe2 FUN_006edbe2 [[006edbe2, 006edbf5]]

float10 __fastcall FUN_006edbe2(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edbed. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x24) + 0xb4))();
    return fVar1;
  }
  return (float10)0;
}


