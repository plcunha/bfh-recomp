// 006ee109 FUN_006ee109 [[006ee109, 006ee11c]]

undefined4 __fastcall FUN_006ee109(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee114. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xe8))();
    return uVar1;
  }
  return 0;
}


