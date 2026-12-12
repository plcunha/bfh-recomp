// 006ee2b7 FUN_006ee2b7 [[006ee2b7, 006ee2ca]]

undefined4 __fastcall FUN_006ee2b7(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee2c2. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xf0))();
    return uVar1;
  }
  return 1;
}


