// 006ed736 FUN_006ed736 [[006ed736, 006ed749]]

uint __fastcall FUN_006ed736(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ed741. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x94))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


