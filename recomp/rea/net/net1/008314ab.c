// 008314ab FUN_008314ab [[008314ab, 0083155a]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

undefined4 FUN_008314ab(void)

{
  undefined2 *puVar1;
  undefined2 uVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  int extraout_ECX;
  undefined4 extraout_EDX;
  int unaff_EBP;
  int iVar6;
  
  FUN_008adf27(0x3c);
  *(undefined4 *)(unaff_EBP + -0x10) = extraout_EDX;
  puVar1 = *(undefined2 **)(unaff_EBP + 8);
  iVar4 = *(int *)(extraout_ECX + 0x14);
  *puVar1 = 0;
  iVar6 = *(int *)(extraout_ECX + 0x14) + -1;
  if (-1 < iVar6) {
    do {
      if (*(uint *)(extraout_ECX + 0x18) < 0x10) {
        iVar3 = extraout_ECX + 4;
      }
      else {
        iVar3 = *(int *)(extraout_ECX + 4);
      }
      if (*(char *)(iVar3 + iVar6) == ':') {
        iVar4 = _substr___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV12_II_Z
                          (unaff_EBP + -0x2c,iVar6 + 1,
                           *(undefined4 *)
                            _npos___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__2IB_exref
                          );
        if (*(uint *)(iVar4 + 0x18) < 0x10) {
          iVar4 = iVar4 + 4;
        }
        else {
          iVar4 = *(int *)(iVar4 + 4);
        }
        uVar2 = atoi(iVar4);
        *puVar1 = uVar2;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        iVar4 = iVar6;
        break;
      }
      iVar6 = iVar6 + -1;
    } while (-1 < iVar6);
  }
  uVar5 = _substr___basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV12_II_Z
                    (unaff_EBP + -0x48,0,iVar4);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_ABV01__Z(uVar5);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  return 1;
}


