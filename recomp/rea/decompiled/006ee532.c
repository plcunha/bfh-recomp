// 006ee532 FUN_006ee532 [[006ee532, 006ee545]]

uint __fastcall FUN_006ee532(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee53d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x2c) + 0xc4))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


