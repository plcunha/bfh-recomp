// 0092c3b1 FUN_0092c3b1 [[0092c3b1, 0092c662]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0092c3b1(void)

{
  uint uVar1;
  int iVar2;
  int extraout_ECX;
  uint uVar3;
  int unaff_EBP;
  undefined4 uVar4;
  
  FUN_008adf27(0xf8);
  uVar3 = *(uint *)(unaff_EBP + 8);
  if ((uVar3 & 0x303c0000) != 0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e2d0);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e9e390);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar2 = FUN_00864e67(5,unaff_EBP + -0x44,0x328,unaff_EBP + -0x28);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    thunk_FUN_00402f3a(iVar2 + 0x40,&UNK_00e9e240);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  uVar1 = *(uint *)(extraout_ECX + 0x14);
  *(uint *)(unaff_EBP + 0xc) = *(uint *)(unaff_EBP + 0xc) & uVar1;
  uVar3 = uVar3 & ~uVar1;
  *(uint *)(unaff_EBP + 8) = uVar3;
  if ((uVar3 == 0) && (*(int *)(unaff_EBP + 0xc) == 0)) {
    return;
  }
  if ((uVar3 & 1) == 0) {
    if ((*(byte *)(unaff_EBP + 0xc) & 1) != 0) {
      if ((((uVar1 | uVar3) & 0x800) != 0) && ((*(uint *)(unaff_EBP + 0xc) & 0x800) == 0)) {
        (**(code **)(*_DAT_0120027c + 0xf4))(extraout_ECX);
      }
      if ((((*(uint *)(extraout_ECX + 0x14) | uVar3) & 0x2000) != 0) &&
         ((*(uint *)(unaff_EBP + 0xc) & 0x2000) == 0)) {
        (**(code **)(*_DAT_0120027c + 0xfc))(extraout_ECX);
      }
      goto LAB_0092c4e0;
    }
    if ((uVar1 & 1) == 0) {
      if ((uVar3 & 0x2000) == 0) {
        if ((*(uint *)(unaff_EBP + 0xc) & 0x2000) != 0) {
          (**(code **)(*_DAT_0120027c + 0x100))(extraout_ECX);
        }
      }
      else {
        (**(code **)(*_DAT_0120027c + 0xfc))(extraout_ECX);
      }
      if ((uVar3 & 0x800) == 0) {
        if ((*(uint *)(unaff_EBP + 0xc) & 0x800) != 0) {
          (**(code **)(*_DAT_0120027c + 0xf8))(extraout_ECX);
        }
      }
      else {
        (**(code **)(*_DAT_0120027c + 0xf4))(extraout_ECX);
      }
    }
  }
  else {
    if ((uVar1 & 0x800) != 0) {
      (**(code **)(*_DAT_0120027c + 0xf8))(extraout_ECX);
    }
    if ((*(uint *)(extraout_ECX + 0x14) & 0x2000) != 0) {
      (**(code **)(*_DAT_0120027c + 0x100))(extraout_ECX);
    }
LAB_0092c4e0:
    FUN_0092b3b2();
  }
  if ((uVar3 & 0x4000) == 0) {
    if ((*(uint *)(unaff_EBP + 0xc) & 0x4000) != 0) {
      (**(code **)(*_DAT_0120027c + 0xf0))(extraout_ECX);
    }
  }
  else {
    (**(code **)(*_DAT_0120027c + 0xec))(extraout_ECX);
  }
  if ((*(uint *)(unaff_EBP + 0xc) & 0x8000) == 0) {
    if ((uVar3 & 0x8000) != 0) {
      FUN_0092b422();
    }
  }
  else {
    FUN_0092b422();
    if (*(int *)(extraout_ECX + 0x34) == 0) {
      *(uint *)(unaff_EBP + 0xc) = *(uint *)(unaff_EBP + 0xc) & 0xffff7fff;
    }
  }
  if ((*(byte *)(unaff_EBP + 8) & 8) == 0) {
    if ((*(byte *)(unaff_EBP + 0xc) & 8) != 0) {
      uVar4 = 0x10;
      goto LAB_0092c5bf;
    }
  }
  else {
    uVar4 = 0;
LAB_0092c5bf:
    FUN_0092b47b(uVar4);
  }
  if ((*(byte *)(unaff_EBP + 8) & 0x10) == 0) {
    if (((*(byte *)(unaff_EBP + 0xc) & 0x10) == 0) || ((*(byte *)(extraout_ECX + 0x14) & 8) != 0))
    goto LAB_0092c5e6;
    uVar4 = 0x10;
  }
  else {
    uVar4 = 0;
  }
  FUN_0092b47b(uVar4);
LAB_0092c5e6:
  if (*(int *)(extraout_ECX + 0x34) == 0) {
    if ((*(uint *)(unaff_EBP + 8) & 0x400) == 0) {
      if ((*(uint *)(unaff_EBP + 0xc) & 0x400) != 0) {
        (**(code **)(*_DAT_0120027c + 0x10c))(extraout_ECX);
      }
    }
    else {
      (**(code **)(*_DAT_0120027c + 0x104))(extraout_ECX);
    }
  }
  *(uint *)(extraout_ECX + 0x14) =
       (*(uint *)(extraout_ECX + 0x14) | *(uint *)(unaff_EBP + 8)) & ~*(uint *)(unaff_EBP + 0xc);
  if ((*(uint *)(unaff_EBP + 8) & 0x100) == 0) {
    if ((*(uint *)(unaff_EBP + 0xc) & 0x100) == 0) {
      return;
    }
    (**(code **)(*_DAT_011d6a30 + 0x18))(extraout_ECX);
  }
  else {
    (**(code **)(*_DAT_011d6a30 + 0x14))(extraout_ECX);
  }
  FUN_0092b39a();
  return;
}


