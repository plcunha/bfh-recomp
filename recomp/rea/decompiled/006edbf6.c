// 006edbf6 FUN_006edbf6 [[006edbf6, 006edc09]]

undefined4 __fastcall FUN_006edbf6(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edc01. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xc0))();
    return uVar1;
  }
  return 0;
}


