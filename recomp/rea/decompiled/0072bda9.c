// 0072bda9 FUN_0072bda9 [[0072bda9, 0072be46]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

int FUN_0072bda9(void)

{
  int *piVar1;
  int iVar2;
  int *extraout_ECX;
  int iVar3;
  int unaff_EBP;
  
  FUN_008adf27(0x1a4);
  iVar3 = 0;
  if (((extraout_ECX[-1] != 0) && (extraout_ECX[-2] != 0)) &&
     (*(int *)(extraout_ECX[0x14] + 0x38) != -1)) {
    piVar1 = (int *)FUN_006eeef3();
    if (piVar1 != (int *)0x0) {
      FUN_006c3e71();
      iVar2 = *piVar1;
      *(undefined4 *)(unaff_EBP + -4) = 0;
      iVar2 = (**(code **)(iVar2 + 0x434))(extraout_ECX[-1],unaff_EBP + -0x1b0);
      if (iVar2 != 0) {
        iVar3 = *(int *)(unaff_EBP + -0x184);
      }
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      FUN_006afc73();
      if (iVar3 != 0) goto LAB_0072be39;
    }
    iVar2 = (**(code **)(*extraout_ECX + 0xf8))();
    if (*(int *)(extraout_ECX[0x14] + 0x38) < iVar2) {
      iVar3 = (**(code **)(*extraout_ECX + 0xf8))();
      return iVar3;
    }
  }
LAB_0072be39:
  return *(int *)(extraout_ECX[0x14] + 0x38) + iVar3;
}


