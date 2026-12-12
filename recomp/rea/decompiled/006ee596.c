// 006ee596 FUN_006ee596 [[006ee596, 006ee5a9]]

undefined4 __fastcall FUN_006ee596(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee5a1. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x1c) + 0x98))();
    return uVar1;
  }
  return 0;
}


