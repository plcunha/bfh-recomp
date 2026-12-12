// 006edb4e FUN_006edb4e [[006edb4e, 006edb5e]]

uint __fastcall FUN_006edb4e(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edb59. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x24))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


