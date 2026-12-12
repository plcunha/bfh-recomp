// 006e6a69 FUN_006e6a69 [[006e6a69, 006e6a9e] [006e6aa0, 006e6aee]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006e6a69(int param_1,int *param_2)

{
  char cVar1;
  undefined4 uVar2;
  int iVar3;
  
  if (param_2 == (int *)0x0) {
    param_2 = (int *)0x0;
    FUN_004a4436(&param_2);
  }
  else {
    uVar2 = (**(code **)(*param_2 + 0x18))(&param_2);
    FUN_004a4436(uVar2);
    if ((param_2 != (int *)0x0) && (*param_2 = *param_2 + -1, *param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_2);
    }
    cVar1 = (**(code **)(**(int **)(param_1 + 0x10) + 300))();
    if ((cVar1 != '\0') && (*(int **)(param_1 + -0x144) != (int *)0x0)) {
      iVar3 = (**(code **)(**(int **)(param_1 + -0x144) + 0x20))();
      if (iVar3 == _DAT_00e53a80) {
        uVar2 = FUN_0091cb47();
        FUN_007c3571(uVar2);
      }
    }
  }
  return;
}


