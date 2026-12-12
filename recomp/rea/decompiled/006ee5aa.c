// 006ee5aa FUN_006ee5aa [[006ee5aa, 006ee5be]]

undefined4 __fastcall FUN_006ee5aa(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee5b5. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x1c) + 0xac))();
    return uVar1;
  }
  return 0xffffffff;
}


