// 006ee3f6 FUN_006ee3f6 [[006ee3f6, 006ee409]]

undefined4 __fastcall FUN_006ee3f6(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee401. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xec))();
    return uVar1;
  }
  return 0;
}


