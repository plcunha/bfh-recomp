// 006e69fc FUN_006e69fc [[006e69fc, 006e6a31] [006e6a33, 006e6a5a]]

void __thiscall FUN_006e69fc(int param_1,int *param_2)

{
  int *piVar1;
  undefined4 uVar2;
  
  piVar1 = param_2;
  if (param_2 == (int *)0x0) {
    param_2 = (int *)0x0;
    FUN_004a4436(&param_2);
    *(undefined4 *)(param_1 + 0xf4) = 0;
  }
  else {
    uVar2 = (**(code **)(*param_2 + 0x18))(&param_2);
    FUN_004a4436(uVar2);
    if ((param_2 != (int *)0x0) && (*param_2 = *param_2 + -1, *param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_2);
    }
    *(int *)(param_1 + 0xf4) = piVar1[9];
  }
  return;
}


