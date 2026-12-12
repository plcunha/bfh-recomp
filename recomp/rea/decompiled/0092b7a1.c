// 0092b7a1 FUN_0092b7a1 [[0092b7a1, 0092b7ce]]

void __fastcall FUN_0092b7a1(int param_1)

{
  if (*(int **)(param_1 + 0x38) != (int *)0x0) {
    (**(code **)(**(int **)(param_1 + 0x38) + 0xf8))();
  }
  if (*(int *)(param_1 + 0x1c) != 0) {
    *(undefined4 *)(param_1 + 0x1c) = 0;
    if (*(int **)(param_1 + 0x3c) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0092b7c7. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (**(code **)(**(int **)(param_1 + 0x3c) + 0xf8))();
      return;
    }
  }
  return;
}


