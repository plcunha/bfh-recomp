// 006e5e2f FUN_006e5e2f [[006e5e2f, 006e5e3f]]

uint __fastcall FUN_006e5e2f(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e3a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x18) + 0x34))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


