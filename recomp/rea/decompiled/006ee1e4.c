// 006ee1e4 FUN_006ee1e4 [[006ee1e4, 006ee1f8]]

undefined4 __fastcall FUN_006ee1e4(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee1ef. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x118))();
    return uVar1;
  }
  return 0x40;
}


