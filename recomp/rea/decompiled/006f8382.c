// 006f8382 FUN_006f8382 [[006f8382, 006f8390]]

void __fastcall FUN_006f8382(int param_1)

{
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006f838d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x1c) + 0x14))();
    return;
  }
  return;
}


