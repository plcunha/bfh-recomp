// 0092ba18 FUN_0092ba18 [[0092ba18, 0092ba2a]]

undefined4 __fastcall FUN_0092ba18(int param_1)

{
  undefined4 uVar1;
  
  if (*(int **)(param_1 + 0x40) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0092ba21. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x40) + 0xe8))();
    return uVar1;
  }
  return 7;
}


