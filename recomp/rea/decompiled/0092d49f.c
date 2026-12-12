// 0092d49f FUN_0092d49f [[0092d49f, 0092d4d5] [0092d4db, 0092d661]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0092d49f(void)

{
  int *piVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  undefined4 *puVar7;
  int *extraout_ECX;
  undefined4 *puVar8;
  int unaff_EBP;
  
  FUN_008adf27(0x10c);
  iVar4 = (**(code **)(*extraout_ECX + 0x28))();
  if ((iVar4 == 0) && ((extraout_ECX[5] & 0x20U) == 0)) {
    iVar4 = (**(code **)(*extraout_ECX + 0x28))();
    if ((iVar4 != 0) || ((*(byte *)(extraout_ECX + 5) & 0x20) != 0)) {
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
  }
  else {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e0e0);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e140);
    piVar1 = (int *)extraout_ECX[9];
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar5 = FUN_00864e67(5,unaff_EBP + -0x3c,0x2e7,unaff_EBP + -0x58);
    iVar4 = *piVar1;
    *(undefined1 *)(unaff_EBP + -4) = 2;
    uVar6 = (**(code **)(iVar4 + 0x28))();
    uVar6 = thunk_FUN_00402f3a(iVar5 + 0x40,&UNK_00e9e0b4,uVar6);
    ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
              (uVar6);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  if (*(char *)((int)extraout_ECX + 0x167) == '\0') {
    *(char *)((int)extraout_ECX + 0x167) = '\x01';
    puVar7 = (undefined4 *)extraout_ECX[0x4a];
    puVar8 = (undefined4 *)*puVar7;
    *(undefined4 **)(unaff_EBP + -0x10) = puVar8;
    while (puVar8 != puVar7) {
      if ((int *)puVar8[4] != (int *)0x0) {
        (**(code **)(*(int *)puVar8[4] + 0x18))();
      }
      FUN_0079ec3d();
      puVar7 = (undefined4 *)extraout_ECX[0x4a];
      puVar8 = *(undefined4 **)(unaff_EBP + -0x10);
    }
    (**(code **)(*_DAT_0120027c + 0x10c))(extraout_ECX);
    iVar4 = (**(code **)(*extraout_ECX + 0xd0))();
    if (iVar4 != 0) {
      (**(code **)(*_DAT_011df164 + 0x14))(6,0x11,extraout_ECX,0);
    }
    if (*(char *)(unaff_EBP + 8) != '\0') {
      if ((int *)extraout_ECX[0xd] != (int *)0x0) {
        (**(code **)(*(int *)extraout_ECX[0xd] + 0xf4))(extraout_ECX);
      }
      *(undefined4 *)(unaff_EBP + -0x1c) = 0;
      *(undefined4 *)(unaff_EBP + -0x18) = 0;
      *(undefined4 *)(unaff_EBP + -0x14) = 0;
      iVar4 = *extraout_ECX;
      *(undefined4 *)(unaff_EBP + -4) = 3;
      (**(code **)(iVar4 + 0xec))();
      FUN_0092d464();
      puVar7 = *(undefined4 **)(unaff_EBP + -0x1c);
      if (puVar7 != *(undefined4 **)(unaff_EBP + -0x18)) {
        do {
          piVar1 = (int *)*puVar7;
          cVar3 = (**(code **)(*piVar1 + 0x38))();
          if (cVar3 == '\0') {
            (**(code **)(*piVar1 + 0x30))(0);
          }
          puVar7 = puVar7 + 1;
        } while (puVar7 != *(undefined4 **)(unaff_EBP + -0x18));
      }
      (**(code **)(*_DAT_0120027c + 0x144))(extraout_ECX);
      FUN_004140da();
    }
  }
  return;
}


