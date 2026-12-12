// 006edbba FUN_006edbba [[006edbba, 006edbcd]]

undefined4 __fastcall FUN_006edbba(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 0x24) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edbc5. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xcc))();
    return uVar1;
  }
  return 0;
}


