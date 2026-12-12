// 006ed892 FUN_006ed892 [[006ed892, 006ed8a5]]

void __fastcall FUN_006ed892(int param_1)

{
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ed89d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x1c) + 0x9c))();
    return;
  }
  return;
}


