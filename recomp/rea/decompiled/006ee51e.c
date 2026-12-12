// 006ee51e FUN_006ee51e [[006ee51e, 006ee531]]

uint __fastcall FUN_006ee51e(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee529. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x2c) + 0xa0))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


