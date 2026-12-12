// 0072c42e FUN_0072c42e [[0072c42e, 0072c5b7]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_0072c42e(void)

{
  uint uVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x1ac);
  piVar3 = (int *)FUN_006eeef3();
  if ((piVar3 != (int *)0x0) && (*(int **)(extraout_ECX[-1] + 0x70) != (int *)0x0)) {
    uVar4 = (**(code **)(**(int **)(extraout_ECX[-1] + 0x70) + 0x40))();
    FUN_006afca5(uVar4);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    if (*(char *)(unaff_EBP + -0x174) != '\0') {
      (**(code **)(*piVar3 + 0x54))();
      piVar3 = (int *)FUN_00465d6f();
      if (((piVar3 != (int *)0x0) &&
          (iVar5 = (**(code **)(*piVar3 + 0x84))(extraout_ECX[-1]), iVar5 != 0)) &&
         (iVar5 = (**(code **)(**(int **)(iVar5 + 0x24) + 0x10))(), iVar5 == DAT_00e99674)) {
        FUN_006ed675();
      }
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    FUN_006afc73();
  }
  if (*(char *)(extraout_ECX[0x14] + 0x41) == '\0') {
    extraout_ECX[6] = 0;
    extraout_ECX[0xb] = 0;
    extraout_ECX[0x10] = 0;
    extraout_ECX[7] = 0;
    extraout_ECX[8] = 0;
    *(undefined1 *)((int)extraout_ECX + 0x47) = 0;
  }
  else if (*(char *)((int)extraout_ECX + 0x47) != '\0') {
    uVar1 = extraout_ECX[6];
    uVar6 = FUN_008649c7();
    if ((uVar1 < uVar6) && (extraout_ECX[0x10] == 1)) {
      extraout_ECX[0x10] = 2;
      FUN_0072c0f7(uVar1);
    }
  }
  (**(code **)(*(int *)extraout_ECX[-1] + 0x54))(2,0);
  if (extraout_ECX[0x10] != 0) {
    return;
  }
  iVar5 = extraout_ECX[0x14];
  if ((*(char *)(iVar5 + 0x43) == '\0') || (*(char *)(iVar5 + 0x29) == '\0')) {
    if (*(char *)(iVar5 + 0x28) == '\0') {
      return;
    }
    cVar2 = (**(code **)(*extraout_ECX + 0x98))();
    if (cVar2 == '\0') {
      return;
    }
  }
  piVar3 = extraout_ECX + -4;
  iVar5 = *piVar3;
  *(int **)(unaff_EBP + -0x14) = piVar3;
  cVar2 = (**(code **)(iVar5 + 0x40))();
  if (cVar2 != '\0') {
    iVar5 = extraout_ECX[-1];
    *(undefined1 *)(unaff_EBP + -0xd) = 1;
    if (((iVar5 != 0) && (iVar5 = *(int *)(iVar5 + 0x34), iVar5 != 0)) &&
       (iVar5 = (**(code **)(**(int **)(iVar5 + 0x24) + 0x10))(), iVar5 == DAT_00e99668)) {
      iVar5 = extraout_ECX[-1];
      iVar7 = (**(code **)(*(int *)(*(int *)(extraout_ECX[-1] + 0x34) + 0x194) + 0x7c))(0);
      if ((iVar7 == iVar5) &&
         (cVar2 = (**(code **)(*(int *)(iVar5 + 0x1c4) + 0x5c))(), cVar2 != '\0')) {
        *(undefined1 *)(unaff_EBP + -0xd) = 0;
      }
      piVar3 = *(int **)(unaff_EBP + -0x14);
    }
    if ((*(char *)(extraout_ECX[0x14] + 0x29) != '\0') && (*(char *)(unaff_EBP + -0xd) != '\0')) {
      (**(code **)(*piVar3 + 0x3c))();
    }
  }
  return;
}


