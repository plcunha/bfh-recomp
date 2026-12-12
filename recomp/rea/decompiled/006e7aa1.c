// 006e7aa1 FUN_006e7aa1 [[006e7aa1, 006e7b0d] [006e7b0f, 006e7b56]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006e7aa1(int param_1,int *param_2)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  
  piVar1 = param_2;
  if (param_2 == (int *)0x0) {
    param_2 = (int *)0x0;
    FUN_004a4436(&param_2);
  }
  else {
    iVar2 = *(int *)(param_1 + 0xc4);
    if (iVar2 == 0) {
      iVar2 = 0;
    }
    else {
      iVar2 = *(int *)(iVar2 + 4);
    }
    if (iVar2 != 0) {
      iVar2 = *(int *)(param_1 + 0xc4);
      if (iVar2 == 0) {
        uVar3 = 0;
      }
      else {
        uVar3 = *(undefined4 *)(iVar2 + 4);
      }
      (**(code **)(*_DAT_011fd0ac + 0x18))(uVar3);
    }
    uVar3 = (**(code **)(*piVar1 + 0x18))(&param_2);
    FUN_004a4436(uVar3);
    if ((param_2 != (int *)0x0) && (*param_2 = *param_2 + -1, *param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_2);
    }
    *(undefined1 *)((int)piVar1 + 0x26a) = 0;
    FUN_006e5c1b();
    (**(code **)(*(int *)(param_1 + -0x194) + 0x54))(0,0x100);
    (**(code **)(*(int *)(param_1 + -0x194) + 0x54))(0,2);
  }
  return;
}


