// 006edb15 FUN_006edb15 [[006edb15, 006edb28]]

uint __fastcall FUN_006edb15(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edb20. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x140))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


