// 0092cb04 FUN_0092cb04 [[0092cb04, 0092cb4a] [0092cb5d, 0092cbcf]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0092cb04(int *param_1,int *param_2)

{
  int *piVar1;
  code *pcVar2;
  int iVar3;
  
  piVar1 = (int *)param_1[0xd];
  if (param_2 != piVar1) {
    if ((piVar1 != (int *)0x0) && (param_2 != (int *)0x0)) {
      (**(code **)(*piVar1 + 0xf4))(param_1);
    }
    param_1[0xe] = 0;
    param_1[0xd] = (int)param_2;
    if (param_2 == (int *)0x0) {
      iVar3 = FUN_00851232();
      if (param_1[0x3d] == iVar3) {
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_1[0x3d]);
    }
    iVar3 = FUN_0040329c(0x40);
    if (iVar3 == 0) {
      iVar3 = 0;
    }
    else {
      iVar3 = FUN_00469c37();
    }
    param_1[5] = param_1[5] & 0xfeffffff;
    param_1[0x3d] = iVar3;
    (**(code **)(*param_1 + 0xf8))();
    param_1[6] = 0;
    if (param_2 == (int *)0x0) {
      (**(code **)(*param_1 + 0x54))(0x8000,0x10);
    }
    FUN_0092b45c();
    if ((param_2 == (int *)0x0) && ((param_1[5] & 0x400U) != 0)) {
      (**(code **)(*_DAT_0120027c + 0x104))(param_1);
    }
    FUN_0091cb1d();
  }
  return;
}


