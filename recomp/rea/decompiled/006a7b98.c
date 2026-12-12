// 006a7b98 FUN_006a7b98 [[006a7b98, 006a7fab]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006a7b98(void)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  int iVar4;
  undefined4 uVar5;
  int *piVar6;
  int *piVar7;
  int extraout_ECX;
  int unaff_EBP;
  float10 fVar8;
  
  FUN_008adf27(0x100);
  if ((((*(byte *)(extraout_ECX + 0x14) & 1) != 0) && (*(int *)(unaff_EBP + 8) != 0x19)) &&
     (*(int *)(unaff_EBP + 8) != 0x18)) {
    return;
  }
  iVar2 = (**(code **)(**(int **)(extraout_ECX + 0x44) + 0x7c))();
  if ((iVar2 != 1) ||
     (cVar1 = *(char *)(extraout_ECX + 0x244), *(undefined1 *)(unaff_EBP + -0xd) = 1, cVar1 == '\0')
     ) {
    *(undefined1 *)(unaff_EBP + -0xd) = 0;
  }
  iVar2 = *(int *)(unaff_EBP + 8);
  *(undefined1 *)(unaff_EBP + -0xe) = 0;
  if (iVar2 < 0x1a) {
    if (iVar2 == 0x19) {
      func_0x006a6256();
      if (*(char *)(unaff_EBP + 0x10) == '\0') {
        func_0x008789ff();
      }
      *(undefined1 *)(extraout_ECX + 0x370) = 0;
      func_0x00724e7f();
      fVar8 = (float10)(**(code **)(**(int **)(extraout_ECX + 0x1a8) + 0x214))();
      *(float *)(extraout_ECX + 0x2d4) = (float)fVar8;
      *(undefined4 *)(extraout_ECX + 0x380) = 0;
      cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
      if (cVar1 != '\0') {
        uVar5 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x10))(extraout_ECX,_DAT_00d51270);
        cVar1 = func_0x004ff728(uVar5);
        if (cVar1 == '\0') {
          uVar5 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x10))();
          FUN_004fbc0b(uVar5);
        }
      }
      cVar1 = FUN_0046659c();
      if (cVar1 == '\0') {
        iVar2 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x10))();
        iVar4 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
        if (((iVar2 == iVar4) && (_DAT_012a1d68 != (int *)0x0)) &&
           (iVar2 = (**(code **)(*_DAT_012a1d68 + 0x308))(), iVar2 != 0)) {
          (**(code **)(*_DAT_012a1d68 + 0x308))();
          FUN_009a7236();
        }
      }
    }
    else {
      if ((iVar2 == 6) || (iVar2 == 10)) {
        if (*(char *)(unaff_EBP + -0xd) != '\0') {
          if (*(char *)(unaff_EBP + 0x10) == '\0') {
            func_0x006a60d6(iVar2,*(undefined4 *)(unaff_EBP + 0xc));
          }
          goto LAB_006a7de3;
        }
        cVar1 = FUN_006a603c();
        if ((cVar1 != '\0') && (iVar2 == 6)) goto LAB_006a7de3;
        goto LAB_006a7e40;
      }
      if (iVar2 != 0x18) goto LAB_006a7f99;
      piVar3 = *(int **)(extraout_ECX + 0x44);
      if (piVar3 == (int *)0x0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00ded314);
        *(undefined4 *)(unaff_EBP + -4) = 0;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00ded320);
        *(undefined1 *)(unaff_EBP + -4) = 1;
        iVar2 = FUN_00864e67(5,unaff_EBP + -0x4c,0xaf8,unaff_EBP + -0x30);
        *(undefined1 *)(unaff_EBP + -4) = 2;
        thunk_FUN_00402f3a(iVar2 + 0x40,&UNK_00ded2fc);
        *(undefined1 *)(unaff_EBP + -4) = 1;
        FUN_0086527b();
        *(undefined1 *)(unaff_EBP + -4) = 0;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      if ((*(char *)(unaff_EBP + 0x10) == '\0') &&
         (iVar2 = (**(code **)(*_DAT_0116f628 + 0x178))(), iVar2 == 1)) {
        iVar2 = (**(code **)(*piVar3 + 0x140))();
        FUN_00878888('\x01' - (iVar2 != 1));
      }
      piVar3 = (int *)(**(code **)(*(int *)(extraout_ECX + 0x194) + 0x10))();
      if (piVar3 != (int *)0x0) {
        iVar2 = (**(code **)(*piVar3 + 0xc4))();
        iVar4 = (**(code **)(*piVar3 + 0x54))();
        if (iVar4 == iVar2) {
          if (*(char *)(unaff_EBP + -0xd) != '\0') {
            func_0x006a61e9();
            (**(code **)(*piVar3 + 0x130))(1);
            iVar2 = *piVar3;
            uVar5 = FUN_008649c7();
            (**(code **)(iVar2 + 0x120))(uVar5);
          }
          piVar7 = *(int **)(extraout_ECX + 0x44);
          if (piVar7 != (int *)0x0) {
            piVar6 = (int *)(**(code **)(*piVar7 + 0x11c))();
            *(int **)(unaff_EBP + -0x14) = piVar6;
            if (((piVar6 != (int *)0x0) && (cVar1 = (**(code **)(*piVar6 + 0x7c))(), cVar1 != '\0'))
               && (piVar3 != *(int **)(unaff_EBP + -0x14))) {
              piVar7 = (int *)(**(code **)(*piVar7 + 0x11c))();
              iVar2 = *piVar3;
              uVar5 = (**(code **)(*piVar7 + 0x60))();
              (**(code **)(iVar2 + 0x344))(uVar5);
            }
          }
          if (((*(char *)(unaff_EBP + -0xd) != '\0') && (*(int *)(extraout_ECX + 0x380) == 0)) &&
             (((cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar1 != '\0' &&
               (cVar1 = (**(code **)(*piVar3 + 0x70))(), cVar1 != '\0')) ||
              (piVar7 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))(), piVar3 == piVar7)))) {
            (**(code **)(*_DAT_0116e390 + 0xd8))(piVar3,0x37);
            *(int *)(extraout_ECX + 0x380) = *(int *)(extraout_ECX + 0x380) + 1;
            piVar7 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
            if ((piVar3 == piVar7) && (_DAT_012a1d68 != (int *)0x0)) {
              (**(code **)(*_DAT_012a1d68 + 0x470))();
            }
          }
        }
      }
      *(undefined1 *)(extraout_ECX + 0x370) = 1;
    }
    iVar2 = *(int *)(unaff_EBP + 8);
  }
  else {
    if (iVar2 != 0x1c) {
      if (0x28 < iVar2) {
        if (iVar2 < 0x2b) {
          FUN_0079dff5(iVar2 == 0x29);
          goto LAB_006a7de3;
        }
        if (iVar2 == 0x36) {
          if ((*(char *)(extraout_ECX + 0x32d) == '\0') && (*(char *)(unaff_EBP + 0x10) == '\0')) {
            func_0x00878e6a();
            FUN_008789a8();
          }
          goto LAB_006a7de3;
        }
      }
LAB_006a7f99:
      FUN_00780b22(iVar2,*(undefined4 *)(unaff_EBP + 0xc),*(undefined4 *)(unaff_EBP + 0x10));
      goto LAB_006a7de3;
    }
LAB_006a7e40:
    *(undefined1 *)(unaff_EBP + -0xe) = 1;
  }
LAB_006a7de3:
  if ((*(int *)(extraout_ECX + 0x2cc) != 0) || (cVar1 = FUN_006a5f62(), cVar1 == '\0')) {
    *(undefined1 *)(unaff_EBP + -0xe) = 0;
  }
  if (*(char *)(unaff_EBP + -0xe) != '\0') {
    FUN_006a62ac(iVar2,*(undefined4 *)(unaff_EBP + 0xc),*(undefined4 *)(unaff_EBP + 0x10));
  }
  return;
}


