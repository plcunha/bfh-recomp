// 006e5ec8 FUN_006e5ec8 [[006e5ec8, 006e5ed8]]

uint __fastcall FUN_006e5ec8(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5ed3. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x40))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


