// 006ee45a FUN_006ee45a [[006ee45a, 006ee46d]]

uint __fastcall FUN_006ee45a(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee465. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xa8))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


