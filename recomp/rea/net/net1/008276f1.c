// 008276f1 FUN_008276f1 [[008276f1, 00827764]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

int FUN_008276f1(void)

{
  int *piVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  int iVar4;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(4);
  *(int *)(unaff_EBP + -0x10) = extraout_ECX + 0x53c;
  FUN_00867bc3();
  *(undefined4 *)(unaff_EBP + -4) = 0;
  piVar1 = (int *)(extraout_ECX + 0x14);
  while ((int *)*piVar1 != *(int **)(extraout_ECX + 0xc)) {
    uVar2 = *(undefined4 *)(unaff_EBP + 0x10);
    uVar3 = *(undefined4 *)(unaff_EBP + 0xc);
    **(undefined4 **)(unaff_EBP + 8) = *(undefined4 *)(*piVar1 + 0xc);
    iVar4 = FUN_008488eb(uVar3,uVar2);
    if (iVar4 != 8) goto LAB_00827750;
    FUN_008290f8();
  }
  *piVar1 = **(int **)(extraout_ECX + 0xc);
  iVar4 = 8;
LAB_00827750:
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  FUN_00867bcc();
  return iVar4;
}


