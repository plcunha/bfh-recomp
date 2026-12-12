// 006ee223 FUN_006ee223 [[006ee223, 006ee238]]

uint __fastcall FUN_006ee223(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee22e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0xb0))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


