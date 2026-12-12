// 0073dbdc FUN_0073dbdc [[0073dbdc, 0073de07]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_0073dbdc(void)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  uint uVar4;
  undefined4 uVar5;
  int extraout_ECX;
  int iVar6;
  int unaff_EBP;
  
  FUN_008adf27(0x108);
  piVar2 = (int *)FUN_00465d6f();
  iVar3 = (**(code **)(*piVar2 + 0x44))();
  if (*(int *)(iVar3 + 8) == 0) {
    iVar3 = *(int *)(unaff_EBP + 8);
    FUN_0069ec2b(unaff_EBP + -0x1c);
    FUN_00813a7e(0xb);
    if (*(int *)(iVar3 + 0x38) == 1) {
      iVar6 = *(int *)(iVar3 + 0x10);
    }
    else {
      iVar6 = *(int *)(iVar3 + 0x14);
    }
    cVar1 = (**(code **)(*piVar2 + 0x16c))();
    if (cVar1 != '\0') {
      piVar2 = (int *)(**(code **)(*piVar2 + 0x14))();
      piVar2 = (int *)(**(code **)(*piVar2 + 0xd0))();
      cVar1 = (**(code **)(*piVar2 + 0x2c))
                        (iVar3,*(undefined4 *)(unaff_EBP + 0xc),*(undefined4 *)(unaff_EBP + 0x10),
                         *(undefined4 *)(unaff_EBP + 0x14));
      if (cVar1 == '\0') {
        return 0;
      }
    }
    if (*(int *)(iVar3 + 0x38) == 1) {
      iVar3 = *(int *)(iVar3 + 0x10);
    }
    else {
      iVar3 = *(int *)(iVar3 + 0x14);
    }
    uVar4 = iVar3 - iVar6;
    if (0x7ff < uVar4) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e1bab8);
      *(undefined4 *)(unaff_EBP + -4) = 0;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e1bae8);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      iVar3 = FUN_00864e67(5,unaff_EBP + -0x38,0xa3,unaff_EBP + -0x54);
      *(undefined1 *)(unaff_EBP + -4) = 2;
      thunk_FUN_00402f3a(iVar3 + 0x40,&UNK_00e1ba58,uVar4);
      __6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_I_Z();
      *(undefined1 *)(unaff_EBP + -4) = 1;
      FUN_0086527b();
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    FUN_0081399c(unaff_EBP + -0x1c);
    *(uint *)(unaff_EBP + 8) = uVar4;
    FUN_00813f05(unaff_EBP + 8,0xb);
    FUN_006a220e();
  }
  else {
    iVar3 = *(int *)(unaff_EBP + 8);
    if (*(int *)(iVar3 + 0x38) == 1) {
      uVar5 = *(undefined4 *)(iVar3 + 0x10);
    }
    else {
      uVar5 = *(undefined4 *)(iVar3 + 0x14);
    }
    *(undefined4 *)(extraout_ECX + 0x34) = uVar5;
    *(undefined4 *)(extraout_ECX + 0x3c) = *(undefined4 *)(extraout_ECX + 0x2c);
    FUN_00813f05(unaff_EBP + 0x10,4);
    if ((*(byte *)(unaff_EBP + 0x10) & 1) != 0) {
      FUN_0058f57e(*(int *)(*(int *)(extraout_ECX + 0x3c) * 0x24 + 8 + *(int *)(extraout_ECX + 0x58)
                           ) + 1,0,8);
    }
    if ((*(byte *)(unaff_EBP + 0x10) & 2) != 0) {
      FUN_0058f57e(*(int *)(*(int *)(extraout_ECX + 0x3c) * 0x24 + 0xc +
                           *(int *)(extraout_ECX + 0x58)) + 1,0,8);
    }
    if ((*(byte *)(unaff_EBP + 0x10) & 4) != 0) {
      FUN_0058f57e(*(int *)(*(int *)(extraout_ECX + 0x3c) * 0x24 + 0x10 +
                           *(int *)(extraout_ECX + 0x58)) + 1,0,8);
    }
    if ((*(byte *)(unaff_EBP + 0x10) & 8) != 0) {
      FUN_0058ed1d(*(undefined1 *)
                    (*(int *)(extraout_ECX + 0x3c) * 0x24 + 0x20 + *(int *)(extraout_ECX + 0x58)));
    }
    if (*(char *)(iVar3 + 0x20) != '\0') {
      *(undefined4 *)(iVar3 + 0x24) = 0;
      *(undefined1 *)(iVar3 + 0x20) = 0;
      return 0;
    }
    if (*(int *)(iVar3 + 0x38) == 1) {
      iVar3 = *(int *)(iVar3 + 0x10);
    }
    else {
      iVar3 = *(int *)(iVar3 + 0x14);
    }
    _DAT_011d3c00 = _DAT_011d3c00 + (iVar3 - *(int *)(extraout_ECX + 0x34));
  }
  return 1;
}


