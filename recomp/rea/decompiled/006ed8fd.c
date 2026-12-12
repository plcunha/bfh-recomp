// 006ed8fd FUN_006ed8fd [[006ed8fd, 006ed921]]

uint __fastcall FUN_006ed8fd(int *param_1)

{
  uint uVar1;
  
  uVar1 = (**(code **)(*param_1 + 0x19c))();
  if (((char)uVar1 != '\0') && (param_1[9] != 0)) {
                    /* WARNING: Could not recover jumptable at 0x006ed918. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(*(int *)param_1[9] + 0xa4))();
    return uVar1;
  }
  return uVar1 & 0xffffff00;
}


