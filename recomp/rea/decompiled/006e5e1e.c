// 006e5e1e FUN_006e5e1e [[006e5e1e, 006e5e2e]]

uint __fastcall FUN_006e5e1e(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e29. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x18) + 0x30))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


