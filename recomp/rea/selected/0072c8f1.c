// 0072c8f1 FUN_0072c8f1 [[0072c8f1, 0072cb9b]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Removing unreachable block (ram,0x0072ca28) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0072c8f1(void)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  int *piVar4;
  int iVar5;
  uint uVar6;
  int extraout_ECX;
  int unaff_EBP;
  float10 fVar7;
  
  FUN_008adf27(0x214);
  iVar2 = *(int *)(unaff_EBP + 8);
  if (*(int *)(iVar2 + 4) == 0) {
    return;
  }
  uVar3 = (**(code **)(**(int **)(iVar2 + 4) + 0x78))();
  FUN_00473d18(uVar3);
  (**(code **)(**(int **)(iVar2 + 4) + 0xc))(DAT_00e997fc);
  piVar4 = *(int **)(*(int *)(iVar2 + 4) + 0x4c);
  *(int **)(unaff_EBP + -0x3c) = piVar4;
  if (piVar4 == (int *)0x0) {
    return;
  }
  uVar3 = (**(code **)(*piVar4 + 0x58))();
  FUN_0044e15a(uVar3);
  piVar4 = (int *)(**(code **)(*(int *)(*(int *)(extraout_ECX + -4) + 0x1c4) + 0x84))(0);
  *(undefined4 *)(unaff_EBP + 8) = 0;
  if (piVar4 != (int *)0x0) {
    FUN_006c3e71();
    iVar5 = *piVar4;
    *(undefined4 *)(unaff_EBP + -4) = 0;
    iVar5 = (**(code **)(iVar5 + 0x434))(*(undefined4 *)(extraout_ECX + -4),unaff_EBP + -0x220);
    if (iVar5 != 0) {
      *(float *)(unaff_EBP + 8) = *(float *)(unaff_EBP + -0x1e8) + (float)_DAT_00d2b190;
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    FUN_006afc73();
    if (*(float *)(unaff_EBP + 8) != 0.0) {
      *(float *)(unaff_EBP + 8) = *(float *)(extraout_ECX + 4) + *(float *)(unaff_EBP + 8);
      if (*(float *)(unaff_EBP + 8) < 0.0) {
        *(undefined4 *)(unaff_EBP + 8) = 0;
      }
      goto LAB_0072c9ea;
    }
  }
  if (*(char *)(iVar2 + 0x10) == '\0') {
    uVar3 = *(undefined4 *)(extraout_ECX + 4);
  }
  else {
    uVar3 = *(undefined4 *)(*(int *)(extraout_ECX + 0x1c) + 0x1c);
  }
  *(undefined4 *)(unaff_EBP + 8) = uVar3;
LAB_0072c9ea:
  if (_DAT_00d7277c < *(float *)(unaff_EBP + 8)) {
    iVar5 = (**(code **)(*DAT_0116e390 + 0x68))();
    uVar6 = iVar5 + *(int *)(iVar2 + 8) & 0x3ff;
    *(float *)(unaff_EBP + -0x14) =
         *(float *)(&DAT_011d2398 + uVar6 * 4) * *(float *)(unaff_EBP + 8);
    cVar1 = *(char *)(iVar2 + 0x10);
    *(float *)(unaff_EBP + 8) =
         *(float *)(&DAT_011d2398 + (uVar6 + 1 & 0x800003ff) * 4) * *(float *)(unaff_EBP + 8);
    if (cVar1 == '\0') {
      *(float *)(unaff_EBP + -0x14) = *(float *)(extraout_ECX + 0xc) + *(float *)(unaff_EBP + -0x14)
      ;
      *(float *)(unaff_EBP + 8) = *(float *)(extraout_ECX + 0x10) + *(float *)(unaff_EBP + 8);
    }
    else {
      *(undefined4 *)(extraout_ECX + 0xc) = *(undefined4 *)(unaff_EBP + -0x14);
      *(undefined4 *)(extraout_ECX + 0x10) = *(undefined4 *)(unaff_EBP + 8);
    }
    fVar7 = (float10)(**(code **)(*(int *)(*(int *)(extraout_ECX + -4) + 0x1c4) + 0x1f8))();
    iVar2 = *(int *)(extraout_ECX + -4);
    *(float *)(unaff_EBP + -0x10) = (float)(fVar7 / (float10)_DAT_00d44520);
    *(float *)(unaff_EBP + -0x38) = *(float *)(unaff_EBP + -0x6c) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x34) = *(float *)(unaff_EBP + -0x68) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x30) = *(float *)(unaff_EBP + -100) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x2c) = *(float *)(unaff_EBP + -0x38) * *(float *)(unaff_EBP + -0x14);
    *(float *)(unaff_EBP + -0x28) = *(float *)(unaff_EBP + -0x34) * *(float *)(unaff_EBP + -0x14);
    *(float *)(unaff_EBP + -0x24) = *(float *)(unaff_EBP + -0x30) * *(float *)(unaff_EBP + -0x14);
    *(float *)(unaff_EBP + -0x20) = *(float *)(unaff_EBP + -0x2c) + *(float *)(unaff_EBP + -0x20);
    *(float *)(unaff_EBP + -0x1c) = *(float *)(unaff_EBP + -0x28) + *(float *)(unaff_EBP + -0x1c);
    *(float *)(unaff_EBP + -0x18) = *(float *)(unaff_EBP + -0x18) + *(float *)(unaff_EBP + -0x24);
    fVar7 = (float10)(**(code **)(*(int *)(iVar2 + 0x1c4) + 0x1f8))();
    *(float *)(unaff_EBP + -0x10) = (float)(fVar7 / (float10)_DAT_00d44520);
    *(float *)(unaff_EBP + -0x2c) = *(float *)(unaff_EBP + -0x7c) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x28) = *(float *)(unaff_EBP + -0x78) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x24) = *(float *)(unaff_EBP + -0x74) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x38) = *(float *)(unaff_EBP + -0x2c) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x34) = *(float *)(unaff_EBP + -0x28) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x30) = *(float *)(unaff_EBP + -0x24) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x20) = *(float *)(unaff_EBP + -0x38) + *(float *)(unaff_EBP + -0x20);
    *(float *)(unaff_EBP + -0x1c) = *(float *)(unaff_EBP + -0x34) + *(float *)(unaff_EBP + -0x1c);
    *(float *)(unaff_EBP + -0x18) = *(float *)(unaff_EBP + -0x30) + *(float *)(unaff_EBP + -0x18);
  }
  iVar2 = *(int *)(extraout_ECX + 0x1c);
  *(float *)(unaff_EBP + 8) = *(float *)(iVar2 + 8) + *(float *)(extraout_ECX + 8);
  *(undefined4 *)(extraout_ECX + 8) = *(undefined4 *)(unaff_EBP + 8);
  if (((0.0 < *(float *)(iVar2 + 8)) && (*(float *)(iVar2 + 0x10) < *(float *)(unaff_EBP + 8))) ||
     ((*(float *)(iVar2 + 8) < 0.0 && (*(float *)(unaff_EBP + 8) < *(float *)(iVar2 + 0x10))))) {
    *(undefined4 *)(extraout_ECX + 8) = *(undefined4 *)(iVar2 + 0x10);
  }
  (**(code **)(**(int **)(unaff_EBP + -0x3c) + 0x5c))(unaff_EBP + -0x20);
  return;
}


