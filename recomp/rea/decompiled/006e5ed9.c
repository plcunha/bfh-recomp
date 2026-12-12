// 006e5ed9 FUN_006e5ed9 [[006e5ed9, 006e5eeb]]

undefined4 __fastcall FUN_006e5ed9(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5ee4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x2c))();
    return uVar1;
  }
  return 0;
}


