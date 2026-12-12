// 0072e9e5 FUN_0072e9e5 [[0072e9e5, 0072ec8a]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0072e9e5(void)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  int *piVar4;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(8);
  if ((*(byte *)((int)extraout_ECX + 0xfd) & 4) == 0) {
    return;
  }
  iVar3 = (**(code **)(*extraout_ECX + 0x4c))(_DAT_00e99668);
  *(bool *)(unaff_EBP + -0xd) = iVar3 != 0;
  if (*(char *)(unaff_EBP + -0xd) == '\0') {
    if ((*(byte *)((int)extraout_ECX + 0xfd) & 2) == 0) {
      if (extraout_ECX[0x40] != 3) {
        return;
      }
      iVar3 = FUN_0040329c(0x1c);
      *(int *)(unaff_EBP + -0x14) = iVar3;
      *(undefined4 *)(unaff_EBP + -4) = 7;
      if (iVar3 != 0) {
        piVar4 = (int *)FUN_007d06ee();
        goto LAB_0072eaee;
      }
    }
    else {
      iVar3 = extraout_ECX[0x40];
      if (iVar3 == 1) {
        iVar3 = FUN_0040329c(0xb4);
        *(int *)(unaff_EBP + -0x14) = iVar3;
        *(undefined4 *)(unaff_EBP + -4) = 4;
        if (iVar3 != 0) {
          piVar4 = (int *)FUN_007d0fa2();
          goto LAB_0072eaee;
        }
      }
      else if (iVar3 == 2) {
        iVar3 = FUN_0040329c(0x110);
        *(int *)(unaff_EBP + -0x14) = iVar3;
        *(undefined4 *)(unaff_EBP + -4) = 5;
        if (iVar3 != 0) {
          piVar4 = (int *)func_0x007d142c();
          goto LAB_0072eaee;
        }
      }
      else {
        if (iVar3 != 3) {
          return;
        }
        iVar3 = FUN_0040329c(600);
        *(int *)(unaff_EBP + -0x14) = iVar3;
        *(undefined4 *)(unaff_EBP + -4) = 6;
        if (iVar3 != 0) {
          piVar4 = (int *)FUN_007d1b81();
          goto LAB_0072eaee;
        }
      }
    }
  }
  else {
    iVar3 = FUN_0040329c(0x124);
    *(int *)(unaff_EBP + -0x14) = iVar3;
    *(undefined4 *)(unaff_EBP + -4) = 3;
    if (iVar3 != 0) {
      piVar4 = (int *)func_0x007d4434();
      goto LAB_0072eaee;
    }
  }
  piVar4 = (int *)0x0;
LAB_0072eaee:
  piVar1 = *(int **)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  (**(code **)(*piVar4 + 0x24))(piVar1);
  (**(code **)(*piVar1 + 0x4c))(_DAT_00e53a60,piVar4);
  (**(code **)(*piVar4 + 8))();
  if (0.0 < (float)extraout_ECX[0x3d]) {
    iVar3 = *piVar4;
    *(float *)(unaff_EBP + 8) = (float)extraout_ECX[0x3d] * (float)_DAT_00d2b030;
    (**(code **)(iVar3 + 0x194))(*(undefined4 *)(unaff_EBP + 8));
  }
  (**(code **)(*piVar4 + 0x1c0))((char)extraout_ECX[0x3f]);
  if (((*(byte *)((int)extraout_ECX + 0xfd) & 2) == 0) && (*(char *)(unaff_EBP + -0xd) == '\0')) {
    return;
  }
  (**(code **)(*piVar1 + 0x54))(8,0);
  (**(code **)(*piVar4 + 0xf8))(extraout_ECX[0x21]);
  (**(code **)(*piVar4 + 0x100))(extraout_ECX + 0x22);
  (**(code **)(*piVar4 + 0x108))(extraout_ECX + 0x25);
  (**(code **)(*piVar4 + 0x110))(extraout_ECX[0x28]);
  (**(code **)(*piVar4 + 0x118))(extraout_ECX + 0x29);
  (**(code **)(*piVar4 + 0x120))(extraout_ECX + 0x2c);
  (**(code **)(*piVar4 + 0x128))(extraout_ECX + 0x2f);
  (**(code **)(*piVar4 + 0x130))(extraout_ECX[0x35]);
  if (*(char *)(unaff_EBP + -0xd) == '\0') {
    if (((*(byte *)((int)extraout_ECX + 0xfd) & 1) == 0) &&
       (cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar2 == '\x01')) {
      (**(code **)(*piVar4 + 0x160))();
    }
    else {
      (**(code **)(*piVar4 + 0x150))();
    }
  }
  (**(code **)(*piVar4 + 0x180))(extraout_ECX[0x83]);
  (**(code **)(*piVar4 + 0x18c))(extraout_ECX[0x36]);
  if (extraout_ECX[0x3e] != -1) {
    (**(code **)(*piVar4 + 0x1a0))(extraout_ECX[0x3e]);
  }
  (**(code **)(*_DAT_011d6a2c + 0x14))(piVar4);
  return;
}


