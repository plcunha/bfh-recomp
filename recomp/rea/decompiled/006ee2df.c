// 006ee2df FUN_006ee2df [[006ee2df, 006ee2f2]]

uint __fastcall FUN_006ee2df(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee2ea. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xdc))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


