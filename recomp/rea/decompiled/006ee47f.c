// 006ee47f FUN_006ee47f [[006ee47f, 006ee49a]]

undefined4 __thiscall FUN_006ee47f(int param_1,undefined4 param_2)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee48e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xb0))();
    return uVar1;
  }
  return param_2;
}


