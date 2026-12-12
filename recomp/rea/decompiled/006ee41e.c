// 006ee41e FUN_006ee41e [[006ee41e, 006ee431]]

uint __fastcall FUN_006ee41e(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee429. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x9c))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


