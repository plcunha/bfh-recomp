// 006edb3d FUN_006edb3d [[006edb3d, 006edb4d]]

undefined4 __fastcall FUN_006edb3d(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edb48. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x20))();
    return uVar1;
  }
  return 0;
}


