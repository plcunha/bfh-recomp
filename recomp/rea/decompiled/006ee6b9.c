// 006ee6b9 FUN_006ee6b9 [[006ee6b9, 006ee6cc]]

uint __fastcall FUN_006ee6b9(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x20) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee6c4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x20) + 0xb4))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


