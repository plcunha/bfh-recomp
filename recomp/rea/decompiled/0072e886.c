// 0072e886 FUN_0072e886 [[0072e886, 0072e9e1]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0072e886(void)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(4);
  if ((*(byte *)((int)extraout_ECX + 0xfd) & 4) == 0) {
    return;
  }
  iVar2 = (**(code **)(*extraout_ECX + 0x4c))(_DAT_00e99668);
  if (iVar2 == 0) {
    if ((*(byte *)((int)extraout_ECX + 0xfd) & 2) == 0) {
      if (extraout_ECX[0x40] != 3) {
        return;
      }
      iVar2 = FUN_0040329c(0x28);
      *(int *)(unaff_EBP + -0x10) = iVar2;
      *(undefined4 *)(unaff_EBP + -4) = 7;
      if (iVar2 != 0) {
        piVar3 = (int *)FUN_007caf6a();
        goto LAB_0072e985;
      }
    }
    else {
      iVar2 = extraout_ECX[0x40];
      if (iVar2 == 1) {
        iVar2 = FUN_0040329c(0x90);
        *(int *)(unaff_EBP + -0x10) = iVar2;
        *(undefined4 *)(unaff_EBP + -4) = 4;
        if (iVar2 != 0) {
          piVar3 = (int *)FUN_007cb7d3();
          goto LAB_0072e985;
        }
      }
      else if (iVar2 == 2) {
        iVar2 = FUN_0040329c(0x94);
        *(int *)(unaff_EBP + -0x10) = iVar2;
        *(undefined4 *)(unaff_EBP + -4) = 5;
        if (iVar2 != 0) {
          piVar3 = (int *)FUN_007cc3b4();
          goto LAB_0072e985;
        }
      }
      else {
        if (iVar2 != 3) {
          return;
        }
        iVar2 = FUN_0040329c(0x1a8);
        *(int *)(unaff_EBP + -0x10) = iVar2;
        *(undefined4 *)(unaff_EBP + -4) = 6;
        if (iVar2 != 0) {
          piVar3 = (int *)func_0x007c4108();
          goto LAB_0072e985;
        }
      }
    }
  }
  else {
    iVar2 = FUN_0040329c(0xfc);
    *(int *)(unaff_EBP + -0x10) = iVar2;
    *(undefined4 *)(unaff_EBP + -4) = 3;
    if (iVar2 != 0) {
      piVar3 = (int *)FUN_007cd196();
      goto LAB_0072e985;
    }
  }
  piVar3 = (int *)0x0;
LAB_0072e985:
  piVar1 = *(int **)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  (**(code **)(*piVar1 + 0x4c))(_DAT_00e53a7c,piVar3);
  (**(code **)(*piVar3 + 8))();
  (**(code **)(*piVar3 + 0x38))(piVar1);
  (**(code **)(*piVar3 + 0x80))((char)extraout_ECX[0x42]);
  (**(code **)(*piVar3 + 0x48))(extraout_ECX[0x44]);
  if (_DAT_011d6a30 != (int *)0x0) {
    (**(code **)(*_DAT_011d6a30 + 0x14))(piVar1);
  }
  return;
}


