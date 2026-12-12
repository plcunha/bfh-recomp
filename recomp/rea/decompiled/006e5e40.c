// 006e5e40 FUN_006e5e40 [[006e5e40, 006e5e50]]

undefined4 __fastcall FUN_006e5e40(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x18) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006e5e4b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x18) + 0x38))();
    return uVar1;
  }
  return 0;
}


