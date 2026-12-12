// 0074662a FUN_0074662a [[0074662a, 007466b5] [007466b7, 0074672a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0074662a(int *param_1,undefined4 param_2)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  int *piVar4;
  int iVar5;
  int *piStack_14;
  int *piStack_10;
  int *piStack_c;
  int *piStack_8;
  
  piStack_c = (int *)param_1[0x95];
  piStack_8 = param_1;
  if (piStack_c != (int *)param_1[0x96]) {
    do {
      iVar1 = *piStack_c;
      if (*(int *)(iVar1 + 0x20) == 0) {
        piVar2 = (int *)0x0;
      }
      else {
        piVar2 = *(int **)(*(int *)(iVar1 + 0x20) + 4);
      }
      if (piVar2 == (int *)0x0) {
        piVar2 = (int *)(**(code **)(*_DAT_011fd0b0 + 0x3c))(iVar1 + 4);
        if (piVar2 == (int *)0x0) {
          uVar3 = FUN_0092fb5f(&piStack_14);
          FUN_006d1c53(uVar3);
          piVar4 = piStack_14;
        }
        else {
          uVar3 = FUN_0092fb5f(&piStack_10);
          FUN_006d1c53(uVar3);
          piVar4 = piStack_10;
        }
        if ((piVar4 != (int *)0x0) && (*piVar4 = *piVar4 + -1, *piVar4 == 0)) {
                    /* WARNING: Subroutine does not return */
          _bf_free_memory_hfe_dice__YAXPAX_Z(piVar4);
        }
      }
      if (piVar2 == piStack_8) {
        piVar2 = (int *)0x0;
      }
      if ((((piVar2 != (int *)0x0) &&
           (iVar5 = (**(code **)(*piVar2 + 0x10))(), iVar5 == _DAT_00e99644)) &&
          (iVar5 = (**(code **)(*piVar2 + 0x10))(), iVar5 == _DAT_00e99644)) &&
         (piVar2 = (int *)FUN_00465d6f(), piVar2 != (int *)0x0)) {
        (**(code **)(*piVar2 + 0x138))(param_2);
        (**(code **)(*piVar2 + 0x140))(iVar1 + 0x28);
      }
      piStack_c = piStack_c + 1;
    } while (piStack_c != (int *)piStack_8[0x96]);
  }
  return;
}


