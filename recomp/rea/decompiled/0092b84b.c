// 0092b84b FUN_0092b84b [[0092b84b, 0092b865]]

void __thiscall FUN_0092b84b(int param_1,undefined4 param_2)

{
  if (*(int **)(param_1 + 0x38) == (int *)0x0) {
    *(undefined4 *)(param_1 + 0x38) = param_2;
    return;
  }
                    /* WARNING: Could not recover jumptable at 0x0092b860. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(**(int **)(param_1 + 0x38) + 0x160))();
  return;
}


