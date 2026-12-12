// 006ee2cb FUN_006ee2cb [[006ee2cb, 006ee2de]]

undefined4 __fastcall FUN_006ee2cb(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee2d6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0xe0))();
    return uVar1;
  }
  return 0;
}


