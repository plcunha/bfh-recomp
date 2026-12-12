// 006a9da3 FUN_006a9da3 [[006a9da3, 006a9f5c] [006a9f62, 006aa1da]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_006a9da3(void)

{
  code *pcVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  int iVar5;
  int *piVar6;
  int iVar7;
  undefined4 *puVar8;
  int *extraout_ECX;
  uint uVar9;
  int unaff_EBP;
  undefined4 uVar10;
  
  FUN_008adf27(0x108);
  if (extraout_ECX[0x4e] != 0) {
    return 0;
  }
  iVar7 = *(int *)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -0x10) = 0xffffffff;
  if ((iVar7 != 0) && (piVar3 = (int *)FUN_004753e9(), piVar3 != (int *)0x0)) {
    uVar4 = (**(code **)(*piVar3 + 0x30))();
    *(undefined4 *)(unaff_EBP + -0x10) = uVar4;
    piVar3 = (int *)FUN_0050e7ad();
    if (piVar3 != (int *)0x0) {
      uVar4 = (**(code **)(*piVar3 + 0x1e4))();
      *(undefined4 *)(unaff_EBP + -0x10) = uVar4;
    }
  }
  iVar5 = (**(code **)(*extraout_ECX + 0x7c))(*(undefined4 *)(unaff_EBP + 0xc));
  *(bool *)(unaff_EBP + -0x11) = iVar7 == iVar5;
  if ((((*(int *)(unaff_EBP + -0x10) != -1) && (*(int *)(unaff_EBP + -0x10) < 9)) &&
      (iVar5 = (**(code **)(*extraout_ECX + 0x7c))(*(undefined4 *)(unaff_EBP + 0xc)), iVar5 != 0))
     && ((cVar2 = FUN_006a5f62(), cVar2 == '\0' && (*(char *)((int)extraout_ECX + 0x23d) == '\0'))))
  {
    return 0;
  }
  if (((iVar7 != 0) && (*(int *)(unaff_EBP + 0xc) == 0)) && ((char)extraout_ECX[0x72] != '\0')) {
    return 0;
  }
  piVar3 = (int *)FUN_0050e7ad();
  if (((piVar3 != (int *)0x0) && (cVar2 = (**(code **)(*piVar3 + 0x1c0))(), cVar2 == '\0')) &&
     ((char)extraout_ECX[0x72] != '\0')) {
    return 0;
  }
  piVar6 = (int *)(**(code **)(*extraout_ECX + 0x10))();
  if (((piVar6 != (int *)0x0) && (piVar3 != (int *)0x0)) &&
     ((cVar2 = (**(code **)(*piVar3 + 0x1c4))(), cVar2 == '\0' &&
      (iVar7 = (**(code **)(*piVar6 + 0x54))(), iVar7 != 0)))) {
    iVar7 = (**(code **)(*piVar6 + 0x54))();
    iVar7 = (**(code **)(**(int **)(iVar7 + 0x24) + 0x10))();
    if (iVar7 == _DAT_00e99880) {
      return 0;
    }
  }
  cVar2 = (**(code **)(extraout_ECX[2] + 0x7c))();
  if ((cVar2 != '\0') && (*(int *)(unaff_EBP + -0x10) != 0xb)) {
    if (piVar3 == (int *)0x0) {
      return 0;
    }
    cVar2 = (**(code **)(*piVar3 + 0x1c8))();
    if (cVar2 == '\0') {
      return 0;
    }
  }
  iVar7 = *(int *)(unaff_EBP + 8);
  if (iVar7 != 0) {
    if (extraout_ECX[6] == 0) {
      iVar5 = 0;
    }
    else {
      iVar5 = *(int *)(extraout_ECX[6] + 4);
    }
    if (iVar5 != 0) {
      if (extraout_ECX[6] == 0) {
        piVar3 = (int *)0x0;
      }
      else {
        piVar3 = *(int **)(extraout_ECX[6] + 4);
      }
      cVar2 = (**(code **)(*piVar3 + 0x3d0))(iVar7,1);
      if (cVar2 != '\0') {
        if (extraout_ECX[6] == 0) {
          iVar5 = 0;
        }
        else {
          iVar5 = *(int *)(extraout_ECX[6] + 4);
        }
        if (iVar5 != 0) {
          if (extraout_ECX[6] == 0) {
            piVar3 = (int *)0x0;
          }
          else {
            piVar3 = *(int **)(extraout_ECX[6] + 4);
          }
          cVar2 = (**(code **)(*piVar3 + 0x3d0))(iVar7,1);
          if (cVar2 != '\0') goto LAB_006aa020;
        }
        pcVar1 = (code *)swi(3);
        uVar4 = (*pcVar1)();
        return uVar4;
      }
    }
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00deddd0);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dede20);
    piVar3 = *(int **)(iVar7 + 0x24);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar5 = FUN_00864e67(5,unaff_EBP + -0x54,0xed8,unaff_EBP + -0x38);
    iVar7 = extraout_ECX[6];
    *(undefined1 *)(unaff_EBP + -4) = 2;
    if (iVar7 == 0) {
      *(undefined4 *)(unaff_EBP + -0x18) = 0;
    }
    else {
      *(undefined4 *)(unaff_EBP + -0x18) = *(undefined4 *)(iVar7 + 4);
    }
    uVar4 = (**(code **)(*piVar3 + 0x28))(&UNK_00dedda4);
    uVar4 = thunk_FUN_00402f3a(iVar5 + 0x40,&UNK_00deddb0,uVar4);
    uVar4 = ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                      (uVar4);
    thunk_FUN_00402f3a(uVar4);
    func_0x0092b01e();
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    iVar7 = *(int *)(unaff_EBP + 8);
  }
LAB_006aa020:
  if (*(char *)((int)extraout_ECX + 0x23d) == '\0') {
    FUN_006a8c62(0);
  }
  piVar3 = extraout_ECX + *(int *)(unaff_EBP + 0xc) * 4;
  uVar9 = 0;
  if (piVar3[0x10] - piVar3[0xf] >> 2 != 0) {
    do {
      if (iVar7 == 0) {
LAB_006aa09f:
        cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))();
        if ((cVar2 != '\0') && (iVar7 = (**(code **)(*extraout_ECX + 0x84))(iVar7), iVar7 != 0)) {
          iVar5 = *extraout_ECX;
          uVar4 = (**(code **)(iVar5 + 0x1bc))(iVar7);
          cVar2 = (**(code **)(iVar5 + 0x80))(iVar7,uVar4);
          if (cVar2 == '\0') {
            return 0;
          }
        }
        uVar4 = *(undefined4 *)(unaff_EBP + 0xc);
        piVar3 = extraout_ECX + *(int *)(unaff_EBP + 0xc) + 0x1d;
        iVar7 = *piVar3;
        uVar10 = *(undefined4 *)(unaff_EBP + -0x10);
        piVar6 = extraout_ECX + *(int *)(unaff_EBP + 0xc) + 0x1a;
        *piVar3 = *piVar6;
        *(int *)(unaff_EBP + -0x18) = iVar7;
        *piVar6 = *(int *)(unaff_EBP + 8);
        cVar2 = (**(code **)(extraout_ECX[2] + 0x50))(uVar10,uVar4);
        if (cVar2 == '\0') {
          *piVar6 = *piVar3;
          *piVar3 = *(int *)(unaff_EBP + -0x18);
          return 0;
        }
        if ((*(int *)(unaff_EBP + 8) != 0) && (*(char *)(unaff_EBP + -0x11) == '\0')) {
          *(undefined1 *)(extraout_ECX + 0x65) = 1;
        }
        cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))();
        if ((cVar2 != '\0') && (iVar7 = (**(code **)(*extraout_ECX + 0x10))(), iVar7 != 0)) {
          uVar4 = (**(code **)(*extraout_ECX + 0x10))();
          *(undefined4 *)(unaff_EBP + -0x18) = uVar4;
          puVar8 = (undefined4 *)func_0x006ae1da(piVar3,unaff_EBP + 8);
          uVar4 = *puVar8;
          *(undefined4 *)(unaff_EBP + -4) = 3;
          uVar10 = 6;
          FUN_0048fa83(6,uVar4);
          FUN_004909c4(uVar10,uVar4);
          *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
          FUN_0047f4ac();
        }
        iVar7 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
        iVar5 = (**(code **)(*extraout_ECX + 0x10))();
        if ((iVar7 == iVar5) && (*(int *)(unaff_EBP + 0xc) == 0)) {
          (**(code **)(*_DAT_011df164 + 0x14))(2,0x1f,extraout_ECX + -0x65,0);
          (**(code **)(*_DAT_011df164 + 0x14))(2,0x20,unaff_EBP + -0x10,0);
        }
        return 1;
      }
      if ((*(int *)(unaff_EBP + 0xc) == -1) || (*(int *)(piVar3[0xf] + uVar9 * 4) == iVar7)) {
        if ((iVar7 != 0) &&
           ((cVar2 = (**(code **)(*(int *)(iVar7 + 0x1c4) + 0x194))(), cVar2 == '\0' &&
            (cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar2 != '\0')))) {
          return 0;
        }
        goto LAB_006aa09f;
      }
      uVar9 = uVar9 + 1;
    } while (uVar9 < (uint)(piVar3[0x10] - piVar3[0xf] >> 2));
  }
  return 0;
}


