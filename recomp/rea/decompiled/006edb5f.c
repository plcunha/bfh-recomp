// 006edb5f FUN_006edb5f [[006edb5f, 006edb6f]]

float10 __fastcall FUN_006edb5f(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edb6a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x24) + 0x28))();
    return fVar1;
  }
  return (float10)0;
}


