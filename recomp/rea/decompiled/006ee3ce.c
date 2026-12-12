// 006ee3ce FUN_006ee3ce [[006ee3ce, 006ee3e1]]

undefined4 __fastcall FUN_006ee3ce(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee3d9. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x118))();
    return uVar1;
  }
  return 1;
}


