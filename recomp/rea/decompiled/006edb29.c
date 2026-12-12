// 006edb29 FUN_006edb29 [[006edb29, 006edb3c]]

uint __fastcall FUN_006edb29(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edb34. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x11c))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


