// 006ee19b FUN_006ee19b [[006ee19b, 006ee1ae]]

float10 __fastcall FUN_006ee19b(int param_1)

{
  float10 fVar1;
  
  if (*(int *)(param_1 + 0x28) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee1a6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    fVar1 = (float10)(**(code **)(**(int **)(param_1 + 0x28) + 0x90))();
    return fVar1;
  }
  return (float10)1;
}


