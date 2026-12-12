// 006ee1af FUN_006ee1af [[006ee1af, 006ee1c5]]

undefined4 __fastcall FUN_006ee1af(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x28) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee1ba. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x28) + 0xac))();
    return uVar1;
  }
  return 0x11cca3c;
}


