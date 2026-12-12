// 006ee5ff FUN_006ee5ff [[006ee5ff, 006ee612]]

undefined4 __fastcall FUN_006ee5ff(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee60a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x2c) + 0xb4))();
    return uVar1;
  }
  return 0;
}


