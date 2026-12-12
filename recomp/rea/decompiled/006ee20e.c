// 006ee20e FUN_006ee20e [[006ee20e, 006ee222]]

undefined4 __fastcall FUN_006ee20e(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ee219. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x120))();
    return uVar1;
  }
  return 0xffffffff;
}


