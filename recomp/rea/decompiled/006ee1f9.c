// 006ee1f9 FUN_006ee1f9 [[006ee1f9, 006ee20d]]

undefined4 __fastcall FUN_006ee1f9(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee204. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x11c))();
    return uVar1;
  }
  return 0x40;
}


