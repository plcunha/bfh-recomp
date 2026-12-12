// 0092b21c FUN_0092b21c [[0092b21c, 0092b26b] [0092b26d, 0092b2a6]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_0092b21c(int *param_1)

{
  int iVar1;
  int *piVar2;
  
  (**(code **)(*_DAT_011fd0ac + 0xe4))(param_1);
  iVar1 = (**(code **)(*_DAT_011fd0ac + 0xdc))();
  param_1[8] = iVar1;
  (**(code **)(*_DAT_011fd0ac + 0xe0))(param_1);
  if (param_1[0x29] != 0) {
    *(undefined4 *)(param_1[0x29] + 4) = 0;
    piVar2 = (int *)param_1[0x29];
    *piVar2 = *piVar2 + -1;
    if (*piVar2 == 0) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(piVar2);
    }
    param_1[0x29] = 0;
  }
  iVar1 = (**(code **)(*param_1 + 0xec))();
  if (iVar1 != 0) {
    piVar2 = (int *)(**(code **)(*param_1 + 0xec))();
    (**(code **)(*piVar2 + 0x158))();
  }
  if ((int *)param_1[0xe] != (int *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0092b2a0. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(*(int *)param_1[0xe] + 0x158))();
    return;
  }
  return;
}


