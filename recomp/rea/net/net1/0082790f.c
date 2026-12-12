// 0082790f FUN_0082790f [[0082790f, 0082797e]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_0082790f(void)

{
  int *piVar1;
  int *piVar2;
  undefined4 uVar3;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(8);
  if (*(char *)(extraout_ECX + 0x474) == '\0') {
    uVar3 = 9;
  }
  else {
    *(int *)(unaff_EBP + -0x14) = extraout_ECX + 0x53c;
    FUN_00867bc3();
    piVar1 = *(int **)(extraout_ECX + 0xc);
    piVar2 = (int *)*piVar1;
    *(undefined4 *)(unaff_EBP + -4) = 0;
    *(int **)(unaff_EBP + -0x10) = piVar2;
    if (piVar2 != piVar1) {
      do {
        FUN_00848716(*(undefined4 *)(extraout_ECX + 0x45c));
        FUN_008290f8();
      } while (*(int *)(unaff_EBP + -0x10) != *(int *)(extraout_ECX + 0xc));
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    FUN_00867bcc();
    uVar3 = 0;
  }
  return uVar3;
}


