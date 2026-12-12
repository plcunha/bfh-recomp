// 006edba6 FUN_006edba6 [[006edba6, 006edbb9]]

void __fastcall FUN_006edba6(int param_1)

{
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edbb1. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x24) + 200))();
    return;
  }
  return;
}


