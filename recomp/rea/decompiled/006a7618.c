// 006a7618 FUN_006a7618 [[006a7618, 006a76cd] [006a76cf, 006a76e2]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006a7618(int *param_1)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  int *piStack_8;
  
  piStack_8 = param_1;
  FUN_00781214();
  (**(code **)(*_DAT_0116f628 + 0x1b4))(param_1);
  (**(code **)(param_1[0x65] + 300))(0x3f800000);
  if ((*(int *)(param_1[0x6a] + 0x3ec) != 0) &&
     (piVar1 = (int *)(**(code **)(**(int **)(param_1[0x6a] + 0x3ec) + 0x50))(),
     piVar1 != (int *)0x0)) {
    iVar2 = (**(code **)(**(int **)(param_1[0x6a] + 0x3ec) + 0x10))();
    if (iVar2 == _DAT_00e99604) {
      (**(code **)(*piVar1 + 0x184))(1);
    }
    (**(code **)(*piVar1 + 0x1c))();
    (**(code **)(*param_1 + 0xf0))(piVar1);
    uVar3 = (**(code **)(*piVar1 + 0x18))(&piStack_8);
    FUN_004a4436(uVar3);
    if ((piStack_8 != (int *)0x0) && (*piStack_8 = *piStack_8 + -1, *piStack_8 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(piStack_8);
    }
    (**(code **)(*piVar1 + 0x100))(1,0,0);
  }
  return;
}


