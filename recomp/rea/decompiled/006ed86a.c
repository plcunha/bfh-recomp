// 006ed86a FUN_006ed86a [[006ed86a, 006ed87d]]

undefined4 __fastcall FUN_006ed86a(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ed875. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0xa4))();
    return uVar1;
  }
  return 0;
}


