// 006ee11d FUN_006ee11d [[006ee11d, 006ee130]]

undefined4 __fastcall FUN_006ee11d(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee128. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xf8))();
    return uVar1;
  }
  return 0;
}


