// 008788d3 FUN_008788d3 [[008788d3, 008788e1]]

void __fastcall FUN_008788d3(int param_1)

{
  if (*(int *)(param_1 + 0x30) != 0) {
                    /* WARNING: Could not recover jumptable at 0x008788de. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(**(int **)(param_1 + 0x30) + 0x3c))();
    return;
  }
  return;
}


