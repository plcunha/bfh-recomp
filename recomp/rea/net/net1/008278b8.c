// 008278b8 FUN_008278b8 [[008278b8, 0082790e]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_008278b8(void)

{
  int iVar1;
  undefined4 uVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0);
  iVar1 = FUN_00829860(*(undefined4 *)(unaff_EBP + 8));
  if (iVar1 == 0) {
    uVar2 = 9;
  }
  else {
    *(int *)(unaff_EBP + 8) = extraout_ECX + 0x53c;
    FUN_00867bc3();
    uVar2 = *(undefined4 *)(extraout_ECX + 0x45c);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    FUN_00848716(uVar2);
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    FUN_00867bcc();
    uVar2 = 0;
  }
  return uVar2;
}


