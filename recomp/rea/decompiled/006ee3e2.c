// 006ee3e2 FUN_006ee3e2 [[006ee3e2, 006ee3f5]]

undefined4 __fastcall FUN_006ee3e2(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee3ed. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xf4))();
    return uVar1;
  }
  return 0;
}


