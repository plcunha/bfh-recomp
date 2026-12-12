// 006ee3ba FUN_006ee3ba [[006ee3ba, 006ee3cd]]

void __fastcall FUN_006ee3ba(int param_1)

{
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee3c5. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x24) + 0x114))();
    return;
  }
  return;
}


