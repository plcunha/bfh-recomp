// 006ee239 FUN_006ee239 [[006ee239, 006ee24c]]

void __fastcall FUN_006ee239(int param_1)

{
  if (*(int *)(param_1 + 0x30) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee244. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x30) + 0x9c))();
    return;
  }
  return;
}


