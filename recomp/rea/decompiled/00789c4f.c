// 00789c4f FUN_00789c4f [[00789c4f, 00789d7b]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined1 FUN_00789c4f(void)

{
  char cVar1;
  int *piVar2;
  undefined4 uVar3;
  int iVar4;
  int iVar5;
  int *extraout_ECX;
  undefined1 uVar6;
  int unaff_EBP;
  uint uVar7;
  
  FUN_008adf27(0x10);
  piVar2 = (int *)FUN_00475a7c();
  piVar2 = (int *)(**(code **)(*piVar2 + 0x34))();
  piVar2 = (int *)(**(code **)(*piVar2 + 4))(*(undefined4 *)(unaff_EBP + 8));
  if (piVar2 == (int *)0x0) {
    return 0;
  }
  FUN_007887e5();
  uVar3 = (**(code **)(*piVar2 + 4))();
  iVar4 = FUN_00787dc1(uVar3);
  if (iVar4 == 0) {
    return 0;
  }
  iVar4 = *(int *)(unaff_EBP + 0xc);
  if (iVar4 < 0) {
    iVar5 = (**(code **)(*extraout_ECX + 0x80))(*(undefined4 *)(unaff_EBP + 8),0);
  }
  else {
    iVar5 = (**(code **)(*extraout_ECX + 0x84))(*(undefined4 *)(unaff_EBP + 8),iVar4);
  }
  if (iVar5 != 0) {
    return 0;
  }
  uVar3 = (**(code **)(*piVar2 + 4))();
  *(undefined4 *)(unaff_EBP + 0xc) = uVar3;
  *(undefined4 *)(unaff_EBP + -0x18) = 0;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  *(undefined4 *)(unaff_EBP + -0x10) = 0;
  *(undefined4 *)(unaff_EBP + -4) = 0x10;
  func_0x00788ffa(piVar2,unaff_EBP + -0x1c);
  FUN_007887e5();
  if (iVar4 < 0) {
    iVar4 = FUN_007882c4(piVar2);
    if (iVar4 < 0) {
      FUN_00451072();
      return 0;
    }
  }
  else {
    cVar1 = FUN_00788263(*(undefined4 *)(unaff_EBP + 0xc),iVar4,*(undefined4 *)(unaff_EBP + 8));
    if (cVar1 == '\0') {
      uVar6 = 0;
      goto LAB_00789d2b;
    }
  }
  *(undefined4 *)(unaff_EBP + 8) = 0;
  uVar7 = *(int *)(unaff_EBP + -0x14) - *(int *)(unaff_EBP + -0x18) >> 2;
  if (uVar7 != 0) {
    do {
      iVar5 = *(int *)(*(int *)(unaff_EBP + -0x18) + *(int *)(unaff_EBP + 8) * 4);
      if (iVar5 != iVar4) {
        (**(code **)(*extraout_ECX + 0x94))(*(undefined4 *)(unaff_EBP + 0xc),iVar5);
      }
      *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 1;
    } while (*(uint *)(unaff_EBP + 8) < uVar7);
  }
  FUN_00787c0e(*(undefined4 *)(unaff_EBP + 0xc));
  uVar6 = 1;
LAB_00789d2b:
  FUN_00451072();
  return uVar6;
}


