// 0079e43f FUN_0079e43f [[0079e43f, 0079e552]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0079e43f(void)

{
  int *piVar1;
  int *piVar2;
  char cVar3;
  int iVar4;
  int *piVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x14);
  if (*(char *)(extraout_ECX + 0x14) != '\0') {
    piVar5 = *(int **)(extraout_ECX + 0x24);
    piVar1 = *(int **)(extraout_ECX + 0x20);
    piVar2 = *(int **)(extraout_ECX + 0x2c);
    *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(extraout_ECX + 0x28);
    *(undefined4 *)(unaff_EBP + -0x10) = *(undefined4 *)(extraout_ECX + 0x30);
    *(undefined4 *)(unaff_EBP + -0x14) = *(undefined4 *)(extraout_ECX + 0x34);
    *(undefined4 *)(unaff_EBP + -0x18) = *(undefined4 *)(extraout_ECX + 0x38);
    if (piVar5 != (int *)0x0) {
      (**(code **)(*piVar5 + 0x14))();
    }
    if (piVar2 != (int *)0x0) {
      (**(code **)(*piVar2 + 0x14))();
    }
    if (piVar1 != (int *)0x0) {
      (**(code **)(*piVar1 + 0x14))();
    }
    if (*(int **)(unaff_EBP + -0x10) != (int *)0x0) {
      (**(code **)(**(int **)(unaff_EBP + -0x10) + 0x14))();
    }
    if (*(int **)(unaff_EBP + -0x14) != (int *)0x0) {
      (**(code **)(**(int **)(unaff_EBP + -0x14) + 0x14))();
    }
    if (*(int **)(unaff_EBP + -0x18) != (int *)0x0) {
      (**(code **)(**(int **)(unaff_EBP + -0x18) + 0x14))();
    }
    if (*(int **)(unaff_EBP + -0x20) != (int *)0x0) {
      (**(code **)(**(int **)(unaff_EBP + -0x20) + 0x10))();
    }
    cVar3 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if (cVar3 != '\0') {
      iVar4 = FUN_0079e287();
      if (iVar4 != 0) {
        piVar5 = (int *)FUN_0079e287();
        uVar6 = (**(code **)(*piVar5 + 0x60))();
        *(undefined4 *)(unaff_EBP + -0x1c) = *(undefined4 *)(*(int *)(extraout_ECX + 0x10) + 0x84);
        *(undefined1 *)(unaff_EBP + -0x18) = 0;
        iVar4 = FUN_0040329c(0x54);
        *(int *)(unaff_EBP + -0x20) = iVar4;
        *(undefined4 *)(unaff_EBP + -4) = 0;
        if (iVar4 == 0) {
          uVar7 = 0;
        }
        else {
          uVar7 = FUN_00590f63(0,0x2b,0,unaff_EBP + -0x1c,8,0);
        }
        iVar4 = *_DAT_0116e390;
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        (**(code **)(iVar4 + 0x98))(uVar6,uVar7);
      }
    }
    *(undefined1 *)(extraout_ECX + 0x14) = 0;
  }
  return;
}


