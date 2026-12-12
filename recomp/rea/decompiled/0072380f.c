// 0072380f FUN_0072380f [[0072380f, 00723948]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_0072380f(void)

{
  int iVar1;
  char *pcVar2;
  undefined4 uVar3;
  int iVar4;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x80);
  *(undefined4 *)(unaff_EBP + 0x5c) = 0;
  *(undefined1 *)(unaff_EBP + 0x62) = 1;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e143fc);
  iVar1 = *_DAT_011df15c;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  *(undefined4 *)(unaff_EBP + 0x5c) = 1;
  pcVar2 = (char *)(**(code **)(iVar1 + 0x50))(unaff_EBP + 0x40,unaff_EBP + 0x62);
  if ((*pcVar2 == '\0') ||
     ((*(int *)(extraout_ECX + 0x1ac) == 1 && (*(int *)(extraout_ECX + 0x138) == 0)))) {
    *(undefined1 *)(unaff_EBP + 99) = 1;
  }
  else {
    *(undefined1 *)(unaff_EBP + 99) = 0;
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  if (*(char *)(unaff_EBP + 99) == '\0') {
    iVar1 = *(int *)(extraout_ECX + 0x16c + *(int *)(extraout_ECX + 0x1ac) * 8);
    if (*(int *)(extraout_ECX + 0x138) == 0) {
      iVar4 = (**(code **)(**(int **)(extraout_ECX + 0x14) + 0x298))(0);
      FUN_00473d18(iVar4 * 0x48 + *(int *)(iVar1 + 4));
      FUN_00469c37();
      FUN_008500ca(unaff_EBP + -0x8c,*(int *)(extraout_ECX + 0x14) + 0x3a8);
      FUN_008500ca(unaff_EBP + -0x4c,*(undefined4 *)(unaff_EBP + 0x6c));
      FUN_00478dfc(*(undefined4 *)(unaff_EBP + 0x6c));
    }
    else {
      FUN_00469c37();
      FUN_004e10ac();
      FUN_006cbe11(unaff_EBP);
      FUN_004128d2(extraout_ECX + 0x240);
    }
    uVar3 = 1;
  }
  else {
    uVar3 = 0;
  }
  ExceptionList = *(void **)(unaff_EBP + -0xc);
  return uVar3;
}


