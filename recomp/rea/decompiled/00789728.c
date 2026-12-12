// 00789728 FUN_00789728 [[00789728, 00789aec]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_00789728(void)

{
  uint uVar1;
  char cVar2;
  undefined4 uVar3;
  int *piVar4;
  int *extraout_ECX;
  uint uVar5;
  int unaff_EBP;
  
  FUN_008adf27(0x44);
  uVar5 = 0;
  if (((extraout_ECX[0x13] == 0) || (uVar1 = *(uint *)(unaff_EBP + 8), uVar1 == 0)) ||
     (extraout_ECX[0x15] != 0)) {
    uVar3 = 0;
  }
  else {
    extraout_ECX[0x18] = 0;
    extraout_ECX[0x15] = uVar1;
    if (*(char *)(unaff_EBP + 0xc) == '\0') {
      extraout_ECX[0x15] = ~extraout_ECX[0x16] & uVar1;
    }
    else {
      extraout_ECX[0x16] = extraout_ECX[0x16] & ~uVar1;
    }
    if ((*(byte *)(extraout_ECX + 0x15) & 1) != 0) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e37ff8);
      *(undefined4 *)(unaff_EBP + -4) = 4;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38000);
      *(undefined4 *)(unaff_EBP + -4) = 5;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38008);
      *(undefined4 *)(unaff_EBP + -4) = 6;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38010);
      *(undefined4 *)(unaff_EBP + -4) = 7;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38018);
      *(undefined4 *)(unaff_EBP + -4) = 8;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38020);
      *(undefined4 *)(unaff_EBP + -4) = 9;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38028);
      *(undefined4 *)(unaff_EBP + -4) = 10;
      func_0x00788071(unaff_EBP + -0x34,0);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    if ((*(byte *)(extraout_ECX + 0x15) & 2) != 0) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38030);
      *(undefined4 *)(unaff_EBP + -4) = 0xb;
      func_0x00788071(unaff_EBP + -0x34,*(undefined4 *)(unaff_EBP + 0xc));
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38038);
      *(undefined4 *)(unaff_EBP + -4) = 0xc;
      func_0x00788071(unaff_EBP + -0x34,*(undefined4 *)(unaff_EBP + 0xc));
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e3803c);
      *(undefined4 *)(unaff_EBP + -4) = 0xd;
      func_0x00788071(unaff_EBP + -0x34,*(undefined4 *)(unaff_EBP + 0xc));
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    if ((extraout_ECX[0x15] & 0x1c0U) != 0) {
      piVar4 = (int *)(**(code **)(*extraout_ECX + 0xa4))();
      uVar1 = extraout_ECX[0x15];
      *(int **)(unaff_EBP + 8) = piVar4;
      if ((char)uVar1 < '\0') {
        uVar5 = 8;
      }
      if ((uVar1 & 0x40) != 0) {
        uVar5 = uVar5 | 7;
      }
      if ((uVar1 & 0x100) != 0) {
        uVar5 = uVar5 | 0x10;
      }
      (**(code **)(*piVar4 + 4))(uVar5);
      (**(code **)(**(int **)(unaff_EBP + 8) + 0x78))();
    }
    if ((*(byte *)(extraout_ECX + 0x15) & 0x20) != 0) {
      FUN_007887e5();
      FUN_004149fa();
      *(undefined4 *)(unaff_EBP + -4) = 0xe;
      cVar2 = FUN_00798779(extraout_ECX,unaff_EBP + -0x18);
      if (cVar2 != '\0') {
        piVar4 = (int *)**(int **)(unaff_EBP + -0x14);
        *(int **)(unaff_EBP + 8) = piVar4;
        if (piVar4 != *(int **)(unaff_EBP + -0x14)) {
          do {
            func_0x00788071((int)piVar4 + 0xc,*(undefined4 *)(unaff_EBP + 0xc));
            FUN_004131ae();
            piVar4 = *(int **)(unaff_EBP + 8);
          } while (piVar4 != (int *)*(int *)(unaff_EBP + -0x14));
        }
      }
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      FUN_004165f6();
    }
    uVar5 = extraout_ECX[0x15];
    if ((uVar5 & 0x1c) != 0) {
      if ((uVar5 & 4) != 0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38040);
        *(undefined4 *)(unaff_EBP + -4) = 0xf;
        func_0x00788071(unaff_EBP + -0x34,*(undefined4 *)(unaff_EBP + 0xc));
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      if ((*(byte *)(extraout_ECX + 0x15) & 8) != 0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38048);
        *(undefined4 *)(unaff_EBP + -4) = 0x10;
        func_0x00788071(unaff_EBP + -0x34,*(undefined4 *)(unaff_EBP + 0xc));
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      if ((*(byte *)(extraout_ECX + 0x15) & 0x10) != 0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38050);
        *(undefined4 *)(unaff_EBP + -4) = 0x11;
        func_0x00788071(unaff_EBP + -0x34,*(undefined4 *)(unaff_EBP + 0xc));
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      uVar5 = extraout_ECX[0x15];
      extraout_ECX[0x17] = extraout_ECX[0x17] & ~(uVar5 & 0x1c);
      extraout_ECX[0x10] = extraout_ECX[0x10] | 2;
    }
    if ((uVar5 & 0x200) != 0) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e38058);
      *(undefined4 *)(unaff_EBP + -4) = 0x12;
      func_0x00788071(unaff_EBP + -0x50,*(undefined4 *)(unaff_EBP + 0xc));
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    uVar3 = 1;
  }
  return uVar3;
}


