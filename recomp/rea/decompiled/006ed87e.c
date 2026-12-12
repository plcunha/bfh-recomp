// 006ed87e FUN_006ed87e [[006ed87e, 006ed891]]

void __fastcall FUN_006ed87e(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ed889. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x14) + 0xa0))();
    return;
  }
  return;
}


