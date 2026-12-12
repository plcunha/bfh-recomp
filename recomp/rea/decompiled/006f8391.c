// 006f8391 FUN_006f8391 [[006f8391, 006f839f]]

void __fastcall FUN_006f8391(int param_1)

{
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006f839c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x1c) + 0x3c))();
    return;
  }
  return;
}


