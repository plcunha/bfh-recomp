// 006edb70 FUN_006edb70 [[006edb70, 006edb83]]

uint __fastcall FUN_006edb70(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edb7b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x10c))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


