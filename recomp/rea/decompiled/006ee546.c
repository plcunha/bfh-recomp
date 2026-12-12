// 006ee546 FUN_006ee546 [[006ee546, 006ee55a]]

undefined4 __fastcall FUN_006ee546(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee551. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x110))();
    return uVar1;
  }
  return 0xffffffff;
}


