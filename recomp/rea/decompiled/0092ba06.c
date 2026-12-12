// 0092ba06 FUN_0092ba06 [[0092ba06, 0092ba17]]

void __fastcall FUN_0092ba06(int param_1)

{
  if (*(int **)(param_1 + 0x40) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0092ba0f. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x40) + 0xe4))();
    return;
  }
  return;
}


