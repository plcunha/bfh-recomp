// 006e5dbf FUN_006e5dbf [[006e5dbf, 006e5dcf]]

undefined4 __fastcall FUN_006e5dbf(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x1c) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5dca. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x1c) + 0x24))();
    return uVar1;
  }
  return 0;
}


