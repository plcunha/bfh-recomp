// 006ee5bf FUN_006ee5bf [[006ee5bf, 006ee5d4]]

uint __fastcall FUN_006ee5bf(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee5ca. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0xfc))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


