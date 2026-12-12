// 0082bfa5 FUN_0082bfa5 [[0082bfa5, 0082c1e1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0082bfa5(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  char cVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  int extraout_ECX;
  int unaff_EBP;
  int iVar7;
  
  FUN_008adf90(0x2c);
  iVar7 = *(int *)(unaff_EBP + 8);
  iVar6 = *(int *)(unaff_EBP + 0x14);
  iVar4 = *(int *)(extraout_ECX + 0xbc);
  *(undefined4 *)(unaff_EBP + -0x34) = *(undefined4 *)(unaff_EBP + 0x1c);
  if (*(int *)(iVar4 + 0xa0) != 1) {
    FUN_0084896c();
    *(undefined4 *)(*(int *)(extraout_ECX + 0xbc) + 0xa0) = 1;
    *(undefined1 *)(extraout_ECX + 0x110) = 0;
    if ((_DAT_011d99ec == (int *)0x0) || (0x1f < *(uint *)(iVar6 + 0x14))) goto LAB_0082c1c8;
    if (*(uint *)(iVar7 + 0x18) < 0x10) {
      iVar7 = iVar7 + 4;
    }
    else {
      iVar7 = *(int *)(iVar7 + 4);
    }
    FUN_008593fe(unaff_EBP + -0x2c,&UNK_00e6b104,iVar7,*(undefined4 *)(unaff_EBP + 0xc));
    *(undefined4 *)(unaff_EBP + -4) = 0;
    if (*(int *)(extraout_ECX + 0xd8) == 0) {
      iVar4 = (**(code **)(*_DAT_011d99ec + 0x10))
                        (unaff_EBP + -0x2c,*(undefined4 *)(unaff_EBP + 0x10));
      *(int *)(extraout_ECX + 0xd8) = iVar4;
      if (iVar4 == 0) {
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        goto LAB_0082c1c8;
      }
    }
    FUN_00826d2a();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    *(undefined4 *)(extraout_ECX + 0xb8) = 3;
    *(undefined1 *)(extraout_ECX + 0xb4) = 1;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  if (*(int *)(extraout_ECX + 0xb8) < 1) {
    *(undefined4 *)(*(int *)(extraout_ECX + 0xbc) + 0xa0) = 0;
    if (*(undefined4 **)(extraout_ECX + 0xd8) != (undefined4 *)0x0) {
      (**(code **)**(undefined4 **)(extraout_ECX + 0xd8))(1);
    }
LAB_0082c0be:
    *(undefined4 *)(extraout_ECX + 0xd8) = 0;
  }
  else {
    if (*(char *)(extraout_ECX + 0xb4) != '\0') {
      uVar5 = FUN_00826d84();
      uVar1 = *(undefined4 *)(unaff_EBP + -0x34);
      uVar2 = *(undefined4 *)(unaff_EBP + 0x20);
      *(undefined4 *)(extraout_ECX + 0xb0) = uVar5;
      iVar6 = FUN_0082b82f(uVar2,iVar6,uVar1);
      if (iVar6 != 0) {
        if (*(undefined4 **)(extraout_ECX + 0xd8) != (undefined4 *)0x0) {
          (**(code **)**(undefined4 **)(extraout_ECX + 0xd8))(1);
        }
        goto LAB_0082c0be;
      }
      *(undefined1 *)(extraout_ECX + 0xb4) = 0;
    }
    do {
      iVar6 = (**(code **)(**(int **)(extraout_ECX + 0xd8) + 0xc))
                        (*(undefined4 *)(extraout_ECX + 0xd4),0x5c0);
      if (iVar6 != 0) {
        FUN_0081408c(*(undefined4 *)(extraout_ECX + 0xd4),iVar6);
        *(undefined4 *)(*(int *)(extraout_ECX + 0xfc) + 0x38) = 1;
        cVar3 = FUN_008492e9(unaff_EBP + -0x38);
        if (cVar3 == '\0') {
          *(undefined4 *)(extraout_ECX + 0xc0) = 0;
        }
        else {
          if (*(int *)(unaff_EBP + -0x38) == 2) {
            FUN_0082bec6();
            goto LAB_0082c1c8;
          }
          if (*(int *)(unaff_EBP + -0x38) == 3) {
            FUN_0082b2d8();
            goto LAB_0082c1c8;
          }
        }
      }
    } while ((*(char *)(unaff_EBP + 0x10) != '\0') &&
            (iVar6 = FUN_00826d44(),
            (uint)(iVar6 - *(int *)(extraout_ECX + 0xb0)) < *(uint *)(unaff_EBP + 0x18) / 3));
    iVar6 = FUN_00826d44();
    if (*(uint *)(unaff_EBP + 0x18) / 3 < (uint)(iVar6 - *(int *)(extraout_ECX + 0xb0))) {
      *(int *)(extraout_ECX + 0xb8) = *(int *)(extraout_ECX + 0xb8) + -1;
      *(undefined1 *)(extraout_ECX + 0xb4) = 1;
    }
  }
LAB_0082c1c8:
  FUN_008ae013();
  return;
}


