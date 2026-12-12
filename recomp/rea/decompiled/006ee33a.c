// 006ee33a FUN_006ee33a [[006ee33a, 006ee34d]]

undefined4 __fastcall FUN_006ee33a(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee345. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x1c) + 0xa0))();
    return uVar1;
  }
  return 0;
}


