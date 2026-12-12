// 00831948 FUN_00831948 [[00831948, 00831aaf]]

void FUN_00831948(void)

{
  short sVar1;
  int iVar2;
  undefined4 uVar3;
  char cVar4;
  undefined2 uVar5;
  int iVar6;
  undefined4 extraout_EDX;
  int unaff_EBP;
  undefined4 *puVar7;
  
  FUN_008adf90(0x5c);
  *(undefined4 *)(unaff_EBP + -0x68) = *(undefined4 *)(unaff_EBP + 8);
  puVar7 = (undefined4 *)(unaff_EBP + -0x58);
  for (iVar6 = 7; iVar6 != 0; iVar6 = iVar6 + -1) {
    *puVar7 = 0;
    puVar7 = puVar7 + 1;
  }
  *(undefined4 *)(unaff_EBP + -0x60) = extraout_EDX;
  *(undefined1 *)(unaff_EBP + -0x48) = 0x10;
  *(undefined4 *)(unaff_EBP + -0x40) = 0;
  *(undefined4 *)(unaff_EBP + -0x44) = 0;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(undefined4 *)(unaff_EBP + -4) = 0;
  FUN_008314ab(unaff_EBP + -100);
  *(undefined4 *)(unaff_EBP + -0x20) = 0;
  *(undefined4 *)(unaff_EBP + -0x1c) = 0;
  *(undefined4 *)(unaff_EBP + -0x18) = 0;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  *(undefined2 *)(unaff_EBP + -0x20) = 2;
  cVar4 = ____8DU__char_traits_D_std__V__allocator_D_1__std__YA_NABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_PBD_Z
                    (unaff_EBP + -0x3c,&UNK_00e6d957);
  if (cVar4 == '\0') {
    iVar6 = *(int *)(unaff_EBP + -0x38);
    if (*(uint *)(unaff_EBP + -0x24) < 0x10) {
      iVar6 = unaff_EBP + -0x38;
    }
    iVar6 = Ordinal_11(iVar6);
    if (iVar6 != -1) {
      if (*(uint *)(unaff_EBP + -0x28) < 0x10) {
        *(int *)(unaff_EBP + -0x1c) = iVar6;
        uVar5 = Ordinal_9(*(undefined4 *)(unaff_EBP + -100));
        puVar7 = *(undefined4 **)(unaff_EBP + -0x60);
        *(undefined2 *)(unaff_EBP + -0x1e) = uVar5;
        *puVar7 = *(undefined4 *)(unaff_EBP + -0x20);
        puVar7[1] = *(undefined4 *)(unaff_EBP + -0x1c);
        puVar7[2] = *(undefined4 *)(unaff_EBP + -0x18);
        puVar7[3] = *(undefined4 *)(unaff_EBP + -0x14);
      }
      goto LAB_008319f3;
    }
  }
  iVar6 = *(int *)(unaff_EBP + -0x38);
  if (*(uint *)(unaff_EBP + -0x24) < 0x10) {
    iVar6 = unaff_EBP + -0x38;
  }
  iVar6 = Ordinal_52(iVar6);
  if (iVar6 == 0) {
    puVar7 = *(undefined4 **)(unaff_EBP + -0x60);
    *puVar7 = 0;
    puVar7[1] = 0;
    puVar7[2] = 0;
    puVar7[3] = 0;
  }
  else {
    sVar1 = *(short *)(iVar6 + 10);
    *(undefined4 *)(unaff_EBP + -0x5c) = 0;
    if (0 < (int)((int)sVar1 + ((int)sVar1 >> 0x1f & 3U)) >> 2) {
      do {
        iVar2 = *(int *)(unaff_EBP + -0x5c);
        *(undefined4 *)(unaff_EBP + -0x1c) = **(undefined4 **)(*(int *)(iVar6 + 0xc) + iVar2 * 4);
        uVar5 = Ordinal_9(*(undefined4 *)(unaff_EBP + -100));
        *(undefined2 *)(unaff_EBP + -0x1e) = uVar5;
        if (iVar2 == 0) {
          iVar2 = *(int *)(unaff_EBP + -0x68);
          puVar7 = *(undefined4 **)(unaff_EBP + -0x60);
          *puVar7 = *(undefined4 *)(unaff_EBP + -0x20);
          puVar7[1] = *(undefined4 *)(unaff_EBP + -0x1c);
          puVar7[2] = *(undefined4 *)(unaff_EBP + -0x18);
          puVar7[3] = *(undefined4 *)(unaff_EBP + -0x14);
          if (iVar2 == 0) break;
        }
        else {
          uVar3 = *(undefined4 *)(*(int *)(unaff_EBP + -0x68) + 4);
          *(undefined4 *)(unaff_EBP + -0x58) = *(undefined4 *)(unaff_EBP + -0x20);
          *(undefined4 *)(unaff_EBP + -0x54) = *(undefined4 *)(unaff_EBP + -0x1c);
          *(undefined4 *)(unaff_EBP + -0x50) = *(undefined4 *)(unaff_EBP + -0x18);
          *(undefined4 *)(unaff_EBP + -0x4c) = *(undefined4 *)(unaff_EBP + -0x14);
          FUN_00832052(uVar3,unaff_EBP + -0x58);
        }
        sVar1 = *(short *)(iVar6 + 10);
        *(int *)(unaff_EBP + -0x5c) = *(int *)(unaff_EBP + -0x5c) + 1;
      } while (*(int *)(unaff_EBP + -0x5c) < (int)((int)sVar1 + ((int)sVar1 >> 0x1f & 3U)) >> 2);
    }
  }
LAB_008319f3:
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  FUN_008ae013();
  return;
}


