// 006ed947 FUN_006ed947 [[006ed947, 006ed95a]]

uint __fastcall FUN_006ed947(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ed952. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0xb8))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


