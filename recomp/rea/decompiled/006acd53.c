// 006acd53 FUN_006acd53 [[006acd53, 006acd9f] [006acda5, 006acf0f] [006acf12, 006acfc7] [006acfc9, 006ad278]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006acd53(void)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  int *piVar5;
  int *piVar6;
  int iVar7;
  int *extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x108);
  piVar6 = *(int **)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -0x10) = 0;
  if (piVar6 == (int *)0x0) {
    return;
  }
  if ((int *)extraout_ECX[0x5e] != (int *)0x0) {
    (**(code **)(*(int *)extraout_ECX[0x5e] + 0x5c))();
  }
  piVar5 = extraout_ECX + 2;
  iVar3 = (**(code **)(*piVar5 + 0x38))();
  if (iVar3 == 0) {
    iVar3 = (**(code **)(*piVar5 + 0x38))();
    if (iVar3 != 0) {
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
  }
  else {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec410);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec428);
    iVar3 = *piVar5;
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar3 = (**(code **)(iVar3 + 0x38))();
    piVar5 = *(int **)(iVar3 + 0x24);
    piVar6 = (int *)piVar6[9];
    uVar4 = FUN_00864e67(5,unaff_EBP + -0x38,0x2cc,unaff_EBP + -0x54);
    *(undefined4 *)(unaff_EBP + -0x10) = uVar4;
    iVar3 = *piVar5;
    *(undefined1 *)(unaff_EBP + -4) = 2;
    uVar4 = (**(code **)(iVar3 + 0x28))();
    uVar4 = (**(code **)(*piVar6 + 0x28))(&UNK_00dec3dc,uVar4);
    uVar4 = thunk_FUN_00402f3a(*(int *)(unaff_EBP + -0x10) + 0x40,&UNK_00dec3fc,uVar4);
    uVar4 = ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                      (uVar4);
    uVar4 = thunk_FUN_00402f3a(uVar4);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar4);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    piVar6 = *(int **)(unaff_EBP + 8);
  }
  if (piVar6 == extraout_ECX + -0x65) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec4ac);
    *(undefined4 *)(unaff_EBP + -4) = 3;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec4c0);
    *(undefined1 *)(unaff_EBP + -4) = 4;
    iVar3 = FUN_00864e67(5,unaff_EBP + -0x54,0x2cd,unaff_EBP + -0x38);
    *(undefined1 *)(unaff_EBP + -4) = 5;
    thunk_FUN_00402f3a(iVar3 + 0x40,&UNK_00dec48c);
    *(undefined1 *)(unaff_EBP + -4) = 4;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 3;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  iVar3 = (**(code **)(*(int *)piVar6[9] + 0x10))();
  if (iVar3 == _DAT_00e99668) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec544);
    *(undefined4 *)(unaff_EBP + -4) = 6;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec580);
    *(undefined1 *)(unaff_EBP + -4) = 7;
    iVar3 = FUN_00864e67(5,unaff_EBP + -0x54,0x2ce,unaff_EBP + -0x38);
    *(undefined1 *)(unaff_EBP + -4) = 8;
    thunk_FUN_00402f3a(iVar3 + 0x40,&UNK_00dec524);
    *(undefined1 *)(unaff_EBP + -4) = 7;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 6;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  else {
    iVar3 = (**(code **)(*(int *)piVar6[9] + 0x10))();
    if (iVar3 == _DAT_00e99668) {
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
  }
  FUN_006a8c62(0);
  uVar4 = (**(code **)(*piVar6 + 0x18))(unaff_EBP + 8);
  FUN_004a4436(uVar4);
  piVar5 = *(int **)(unaff_EBP + 8);
  if ((piVar5 != (int *)0x0) && (*piVar5 = *piVar5 + -1, *piVar5 == 0)) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(piVar5);
  }
  piVar5 = (int *)FUN_00465d6f();
  *(int **)(unaff_EBP + -0x10) = piVar5;
  if (((((piVar5 != (int *)0x0) &&
        (iVar3 = (**(code **)(*piVar5 + 0x40))(), *(int *)(iVar3 + 8) != 0)) ||
       (iVar3 = (**(code **)(*(int *)piVar6[9] + 0x10))(), iVar3 == _DAT_00e997ec)) &&
      ((piVar6 = (int *)FUN_00465d6f(), piVar6 != (int *)0x0 &&
       (iVar3 = (**(code **)(*piVar6 + 0x7c))(0), iVar3 != 0)))) &&
     (iVar7 = (**(code **)(**(int **)(iVar3 + 0x24) + 0x10))(), iVar7 == _DAT_00e99674)) {
    uVar4 = FUN_006edc7a();
    *(undefined4 *)(unaff_EBP + 8) = uVar4;
    cVar2 = (**(code **)(*(int *)(iVar3 + 0x1c4) + 0x5c))();
    if ((cVar2 != '\0') || (*(int *)(unaff_EBP + 8) == 3)) {
      if (*(int *)(unaff_EBP + 8) == 3) {
        FUN_006ed75e();
      }
      iVar3 = FUN_006a8341();
      *(int *)(unaff_EBP + 8) = iVar3;
      if (iVar3 != 0) {
        iVar7 = *extraout_ECX;
        *(undefined1 *)((int)extraout_ECX + 0x23d) = 1;
        uVar4 = (**(code **)(iVar7 + 0x1bc))(iVar3);
        (**(code **)(iVar7 + 0x80))(*(undefined4 *)(unaff_EBP + 8),uVar4);
        *(undefined1 *)((int)extraout_ECX + 0x23d) = 0;
        piVar5 = *(int **)(unaff_EBP + -0x10);
      }
    }
  }
  if ((piVar5 == (int *)0x0) || (iVar3 = (**(code **)(*piVar5 + 0x40))(), *(int *)(iVar3 + 8) == 0))
  {
    *(undefined4 *)(unaff_EBP + 8) = 0;
    piVar6 = extraout_ECX + 0x2e;
    do {
      if (*piVar6 != -1) {
        (**(code **)(extraout_ECX[1] + 0x14))(*piVar6);
        piVar5 = (int *)FUN_0050e7ad();
        if ((piVar5 == (int *)0x0) || (cVar2 = (**(code **)(*piVar5 + 0x20c))(), cVar2 != '\0')) {
          (**(code **)(extraout_ECX[1] + 0x14))(*piVar6);
          piVar5 = (int *)FUN_004753e9();
          (**(code **)(*piVar5 + 0x2c))();
          *(undefined1 *)(*(int *)(unaff_EBP + 8) + 0x2a8 + (int)extraout_ECX) = 1;
        }
        else {
          *(undefined1 *)(*(int *)(unaff_EBP + 8) + 0x2a8 + (int)extraout_ECX) = 0;
        }
      }
      *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 1;
      piVar6 = piVar6 + 1;
    } while (*(int *)(unaff_EBP + 8) < 2);
    *(undefined1 *)((int)extraout_ECX + 0x2ab) = 0;
  }
  else {
    *(undefined4 *)(unaff_EBP + 8) = 0;
    piVar6 = extraout_ECX + 0x2e;
    do {
      if (*piVar6 != -1) {
        (**(code **)(extraout_ECX[1] + 0x14))(*piVar6);
        piVar5 = (int *)FUN_0050e7ad();
        if ((piVar5 == (int *)0x0) || (cVar2 = (**(code **)(*piVar5 + 0x208))(), cVar2 != '\0')) {
          (**(code **)(extraout_ECX[1] + 0x14))(*piVar6);
          piVar5 = (int *)FUN_004753e9();
          (**(code **)(*piVar5 + 0x2c))();
          *(undefined1 *)(*(int *)(unaff_EBP + 8) + 0x2a8 + (int)extraout_ECX) = 1;
        }
        else {
          *(undefined1 *)(*(int *)(unaff_EBP + 8) + 0x2a8 + (int)extraout_ECX) = 0;
        }
      }
      *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 1;
      piVar6 = piVar6 + 1;
    } while (*(int *)(unaff_EBP + 8) < 2);
    *(undefined1 *)((int)extraout_ECX + 0x2ab) = 1;
    if ((int *)extraout_ECX[0x34] != (int *)0x0) {
      (**(code **)(*(int *)extraout_ECX[0x34] + 0x54))(1,0);
    }
  }
  if (extraout_ECX[0x5d] != 0) {
    FUN_00893949();
  }
  extraout_ECX[0x46] = 0;
  extraout_ECX[0x45] = 0;
  extraout_ECX[0x49] = 0;
  extraout_ECX[0x47] = 0;
  extraout_ECX[0x42] = 0;
  FUN_006ac83f(0);
  *(undefined4 *)(unaff_EBP + -0x1c) = 0;
  *(undefined4 *)(unaff_EBP + -0x18) = 0;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  FUN_004128d2(unaff_EBP + -0x1c);
  FUN_006a8e56();
  *(undefined1 *)(extraout_ECX + 0x72) = 0;
  piVar6 = extraout_ECX + 0x1a;
  iVar3 = 3;
  do {
    if ((*piVar6 != 0) &&
       (piVar5 = (int *)(**(code **)(*(int *)*piVar6 + 0x50))(_DAT_00d3a984,_DAT_00d3a984),
       piVar5 != (int *)0x0)) {
      (**(code **)(*piVar5 + 0xbc))();
    }
    piVar6 = piVar6 + 1;
    iVar3 = iVar3 + -1;
  } while (iVar3 != 0);
  FUN_006a5d63();
  *(undefined2 *)(extraout_ECX + 0xaa) = 0;
  *(undefined1 *)((int)extraout_ECX + 0x2aa) = 0;
  cVar2 = FUN_006a5f62();
  if (cVar2 == '\0') {
    FUN_00723f60();
  }
  return;
}


