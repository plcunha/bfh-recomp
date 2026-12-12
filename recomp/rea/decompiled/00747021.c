// 00747021 FUN_00747021 [[00747021, 007470f2]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00747021(void)

{
  char cVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 uVar4;
  int extraout_ECX;
  uint uVar5;
  int unaff_EBP;
  
  FUN_008adf27(0x1c);
  uVar4 = *(undefined4 *)(unaff_EBP + 8);
  uVar2 = _substr___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV12_II_Z
                    (unaff_EBP + -0x28,0,2);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  cVar1 = ____8DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                    (uVar2,&UNK_00e1d7ac);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  if ((cVar1 != '\0') &&
     (uVar5 = 0, *(int *)(extraout_ECX + 0x10) - *(int *)(extraout_ECX + 0xc) >> 2 != 0)) {
    do {
      iVar3 = FUN_0085924a();
      if (iVar3 == 0) {
        _DAT_011d4038 = uVar5;
        return;
      }
      uVar5 = uVar5 + 1;
    } while (uVar5 < (uint)(*(int *)(extraout_ECX + 0x10) - *(int *)(extraout_ECX + 0xc) >> 2));
  }
  uVar4 = (**(code **)(*(int *)(extraout_ECX + -0x248) + 0x124))(uVar4);
  *(undefined4 *)(unaff_EBP + 8) = uVar4;
  FUN_007479af(unaff_EBP + 8);
  _DAT_011d4038 = (*(int *)(extraout_ECX + 0x10) - *(int *)(extraout_ECX + 0xc) >> 2) + -1;
  return;
}


