// 006ee613 FUN_006ee613 [[006ee613, 006ee626]]

undefined4 __fastcall FUN_006ee613(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee61e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x2c) + 0xbc))();
    return uVar1;
  }
  return 0;
}


