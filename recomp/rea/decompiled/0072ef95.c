// 0072ef95 FUN_0072ef95 [[0072ef95, 0072f02a]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_0072ef95(void)

{
  uint uVar1;
  int extraout_ECX;
  int unaff_EBP;
  undefined4 uVar2;
  undefined1 auStack_20 [16];
  undefined4 uStack_10;
  undefined4 uStack_c;
  uint uStack_8;
  undefined4 uStack_4;
  
  uStack_4 = 0x20;
  uStack_8 = 0x72efa1;
  FUN_008adf27();
  uVar1 = *(uint *)(unaff_EBP + 8);
  if (uVar1 < (uint)(*(int *)(extraout_ECX + 0xbc) - *(int *)(extraout_ECX + 0xb8) >> 5)) {
    *(undefined4 *)(*(int *)(extraout_ECX + 0xb8) + 0x1c + uVar1 * 0x20) =
         *(undefined4 *)(unaff_EBP + 0x10);
  }
  else {
    uStack_8 = *(int *)(extraout_ECX + 0xbc) - *(int *)(extraout_ECX + 0xb8) >> 5;
    if (uStack_8 < uVar1 + 1) {
      uStack_8 = uVar1 + 1;
    }
    uStack_c = 0x72efd1;
    FUN_006e1f82();
    *(undefined1 **)(unaff_EBP + 0x10) = auStack_20;
    uVar2 = *(undefined4 *)(unaff_EBP + 0xc);
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z(uVar2);
    uStack_c = FUN_00413621(uVar2);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    uStack_10 = 0x72f004;
    FUN_006e108b();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    uStack_c = 0x72f011;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  return;
}


