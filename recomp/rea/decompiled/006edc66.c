// 006edc66 FUN_006edc66 [[006edc66, 006edc79]]

undefined4 __fastcall FUN_006edc66(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edc71. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x124))();
    return uVar1;
  }
  return 0;
}


