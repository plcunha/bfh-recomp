// 006edbce FUN_006edbce [[006edbce, 006edbe1]]

uint __fastcall FUN_006edbce(int param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edbd9. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x130))();
    return uVar1;
  }
  return in_EAX & 0xffffff00;
}


