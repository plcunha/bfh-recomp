// 006eee2e FUN_006eee2e [[006eee2e, 006eee83] [006eee85, 006eeeb9]]

void __thiscall FUN_006eee2e(int param_1,int *param_2)

{
  int *piVar1;
  int *piVar2;
  undefined4 uVar3;
  int iVar4;
  
  piVar1 = param_2;
  if (*(int *)(param_1 + 0x20) != 0) {
    if (*(int *)(param_1 + 0x7c) == 0) {
      piVar2 = (int *)0x0;
    }
    else {
      piVar2 = *(int **)(*(int *)(param_1 + 0x7c) + 4);
    }
    if (param_2 != piVar2) {
      (**(code **)(**(int **)(param_1 + 0x20) + 0x68))();
    }
  }
  if (piVar1 == (int *)0x0) {
    param_2 = (int *)0x0;
    FUN_0050163c(&param_2);
  }
  else {
    uVar3 = (**(code **)(*piVar1 + 0x18))(&param_2);
    FUN_0050163c(uVar3);
    if ((param_2 != (int *)0x0) && (*param_2 = *param_2 + -1, *param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_2);
    }
    iVar4 = (**(code **)(*piVar1 + 0x1d0))();
    (**(code **)(*(int *)(param_1 + -0x2c) + 0x28))(2 < iVar4);
  }
  return;
}


