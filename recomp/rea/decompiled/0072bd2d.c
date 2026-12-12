// 0072bd2d FUN_0072bd2d [[0072bd2d, 0072bda8]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

int FUN_0072bd2d(void)

{
  int *piVar1;
  int iVar2;
  int extraout_ECX;
  int iVar3;
  int unaff_EBP;
  
  FUN_008adf27(0x1a4);
  iVar3 = 0;
  if (((*(int *)(extraout_ECX + -4) != 0) && (*(int *)(extraout_ECX + -8) != 0)) &&
     (*(int *)(*(int *)(extraout_ECX + 0x50) + 0x34) != -1)) {
    piVar1 = (int *)FUN_006eeef3();
    if (piVar1 != (int *)0x0) {
      FUN_006c3e71();
      iVar2 = *piVar1;
      *(undefined4 *)(unaff_EBP + -4) = 0;
      iVar2 = (**(code **)(iVar2 + 0x434))(*(undefined4 *)(extraout_ECX + -4),unaff_EBP + -0x1b0);
      if (iVar2 != 0) {
        iVar3 = *(int *)(unaff_EBP + -0x188);
      }
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      FUN_006afc73();
    }
  }
  return *(int *)(*(int *)(extraout_ECX + 0x50) + 0x34) + iVar3;
}


