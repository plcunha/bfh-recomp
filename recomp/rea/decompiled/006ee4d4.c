// 006ee4d4 FUN_006ee4d4 [[006ee4d4, 006ee4e7]]

undefined4 __fastcall FUN_006ee4d4(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee4df. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x2c) + 0x9c))();
    return uVar1;
  }
  return 0;
}


