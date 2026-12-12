// 00763ca9 FUN_00763ca9 [[00763ca9, 00763d0a]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_00763ca9(void)

{
  int iVar1;
  undefined4 uVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(4);
  if ((*(byte *)(extraout_ECX + 0x6ec) & 0x40) == 0) {
    iVar1 = FUN_0040329c(0x2c4);
    *(int *)(unaff_EBP + -0x10) = iVar1;
    *(undefined4 *)(unaff_EBP + -4) = 1;
    if (iVar1 != 0) {
      uVar2 = func_0x007a88ad(extraout_ECX);
      return uVar2;
    }
  }
  else {
    iVar1 = FUN_0040329c(700);
    *(int *)(unaff_EBP + -0x10) = iVar1;
    *(undefined4 *)(unaff_EBP + -4) = 0;
    if (iVar1 != 0) {
      uVar2 = func_0x007a9cc3(extraout_ECX);
      return uVar2;
    }
  }
  return 0;
}


