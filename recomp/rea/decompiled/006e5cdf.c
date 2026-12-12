// 006e5cdf FUN_006e5cdf [[006e5cdf, 006e5cf0]]

undefined4 __fastcall FUN_006e5cdf(int param_1)

{
  undefined4 uVar1;
  
  if (*(int **)(param_1 + -0x150) != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x006e5ceb. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + -0x150) + 0x58))();
    return uVar1;
  }
  return 0;
}


