// 00408d3b FUN_00408d3b [[00408d3b, 00408d7c] [00408d7e, 004095bd]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00408d3b(char param_1,char param_2)

{
  undefined *puVar1;
  char cVar2;
  undefined1 uVar3;
  undefined4 uVar4;
  int *piVar5;
  char *pcVar6;
  undefined4 *puVar7;
  int iVar8;
  int extraout_ECX;
  undefined auStack_120 [56];
  undefined1 auStack_e8 [20];
  undefined4 uStack_d4;
  undefined4 *puStack_d0;
  undefined4 uStack_cc;
  undefined4 **ppuStack_c8;
  char *pcStack_c4;
  int *piStack_c0;
  undefined4 **ppuStack_bc;
  undefined4 uStack_b8;
  undefined4 **ppuStack_b4;
  int **ppiStack_b0;
  undefined4 uStack_ac;
  undefined1 *puStack_a8;
  undefined4 *puStack_a4;
  undefined4 *puStack_a0;
  undefined1 **ppuStack_9c;
  undefined4 *puStack_98;
  undefined4 *puStack_94;
  undefined4 **ppuStack_90;
  undefined4 uStack_8c;
  undefined4 uStack_88;
  undefined4 **ppuStack_84;
  undefined4 *puStack_80;
  undefined4 *puStack_7c;
  int iStack_78;
  int *piStack_74;
  undefined4 auStack_70 [7];
  undefined4 auStack_54 [7];
  undefined *puStack_38;
  int *piStack_34;
  undefined4 *puStack_30;
  int *piStack_2c;
  undefined1 uStack_27;
  char cStack_26;
  char cStack_25;
  undefined4 auStack_24 [7];
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&piStack_74;
  piStack_74 = (int *)0xbc;
  iStack_78 = 0x408d5c;
  FUN_008adf27();
  puStack_38 = (undefined *)0x0;
  iStack_78 = *(int *)(extraout_ECX + 0x118);
  *(undefined1 *)(extraout_ECX + 0xb6) = 0;
  cStack_26 = '\x01';
  if (iStack_78 != 0) {
                    /* WARNING: Subroutine does not return */
    puStack_7c = (undefined4 *)&UNK_00408d7d;
    _bf_free_memory_hfe_dice__YAXPAX_Z();
  }
  iStack_78 = 1;
  puStack_7c = (undefined4 *)0x408d85;
  uVar4 = FUN_0040329c();
  *(undefined4 *)(extraout_ECX + 0x118) = uVar4;
  iStack_78 = 0x408d91;
  cVar2 = FUN_0046659c();
  if (cVar2 == '\0') {
    iStack_78 = 0xd297bc;
    puStack_7c = (undefined4 *)0x408da6;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    iStack_78 = 0;
    puStack_7c = auStack_54;
    puStack_80 = (undefined4 *)0x408db9;
    piVar5 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
    iStack_78 = 0xffffffff;
    puStack_80 = (undefined4 *)0x408dc7;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    puStack_80 = (undefined4 *)0x1;
    ppuStack_84 = (undefined4 **)0x408dd3;
    (**(code **)(*piVar5 + 0xe4))();
  }
  if (param_2 != '\0') {
    *(undefined1 *)(extraout_ECX + 0x84) = 0;
  }
  iStack_78 = 0x408de5;
  cVar2 = FUN_0046659c();
  if (cVar2 == '\0') {
    iStack_78 = 0x408dfb;
    piVar5 = (int *)(**(code **)(**(int **)(*(int *)(extraout_ECX + 0x18) + 0x10) + 0x80))();
    iStack_78 = 0x408e04;
    cVar2 = (**(code **)(*piVar5 + 0x48))();
    if (cVar2 != '\0') {
      iStack_78 = 0x408e0f;
      cVar2 = (**(code **)(*piVar5 + 0x44))();
      *(uint *)(extraout_ECX + 0x94) = (cVar2 != '\0') + 1;
      iStack_78 = 0x408e24;
      (**(code **)(*piVar5 + 0x4c))();
    }
    *(undefined4 *)(extraout_ECX + 0x90) = *(undefined4 *)(extraout_ECX + 0x94);
    if (param_1 != '\0') {
      iStack_78 = 0xd298e4;
      uStack_27 = 1;
      puStack_7c = (undefined4 *)0x408e48;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      puStack_7c = (undefined4 *)&uStack_27;
      puStack_80 = auStack_54;
      iStack_78 = 7;
      ppuStack_84 = (undefined4 **)0x408e62;
      pcVar6 = (char *)(**(code **)(*DAT_011df15c + 0x50))();
      iStack_78 = 0xffffffff;
      *(uint *)(extraout_ECX + 0x90) = (*pcVar6 != '\0') + 1;
      ppuStack_84 = (undefined4 **)0x408e7c;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(extraout_ECX + 0x94) = *(undefined4 *)(extraout_ECX + 0x90);
    }
    iStack_78 = 1;
    puStack_7c = (undefined4 *)0x0;
    *(undefined1 *)(extraout_ECX + 0x98) = 1;
    puStack_80 = (undefined4 *)0x408e9a;
    FUN_00406f50();
  }
  iStack_78 = 0xd298f8;
  uStack_27 = 0;
  puStack_7c = (undefined4 *)0x408eac;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
  puStack_7c = (undefined4 *)&uStack_27;
  puStack_80 = auStack_54;
  iStack_78 = 8;
  ppuStack_84 = (undefined4 **)0x408ec6;
  pcVar6 = (char *)(**(code **)(*DAT_011df15c + 0x50))();
  cStack_25 = *pcVar6;
  iStack_78 = 0xffffffff;
  ppuStack_84 = (undefined4 **)0x408ed7;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  if (cStack_25 != '\0') {
    ppuStack_84 = (undefined4 **)0xd29904;
    uStack_88 = 0x408eef;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    uStack_88 = 2;
    uStack_8c = _DAT_00d3a720;
    puStack_98 = auStack_54;
    ppuStack_90 = _DAT_00d3a700;
    puStack_94 = &DAT_0116e390;
    iStack_78 = 9;
    ppuStack_9c = (undefined1 **)0x408f15;
    uStack_88 = FUN_004065fc();
    iStack_78._0_1_ = 10;
    uStack_8c = 0x408f25;
    (**(code **)(*DAT_011df160 + 0x40))();
    iStack_78 = CONCAT31(iStack_78._1_3_,9);
    uStack_8c = 0x408f32;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    iStack_78 = 0xffffffff;
    uStack_8c = 0x408f3e;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    uStack_8c = 0x408f49;
    cVar2 = (**(code **)(*DAT_0116e390 + 0x14))();
    if (cVar2 == '\0') goto LAB_004093d1;
    uStack_8c = 0xd2990c;
    ppuStack_90 = (undefined4 **)0x408f62;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    ppuStack_90 = (undefined4 **)&UNK_00d264af;
    iStack_78 = 0xb;
    puStack_94 = (undefined4 *)0x408f77;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_94 = auStack_70;
    puStack_98 = auStack_54;
    iStack_78._0_1_ = 0xc;
    ppuStack_9c = (undefined1 **)0x408f8e;
    FUN_0048483a();
    iStack_78 = CONCAT31(iStack_78._1_3_,0xb);
    puStack_94 = (undefined4 *)0x408f9b;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    iStack_78 = 0xffffffff;
    puStack_94 = (undefined4 *)0x408fa7;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    puStack_94 = _DAT_00d3a704;
    puStack_98 = (undefined4 *)0x408fb8;
    piStack_2c = (int *)(**(code **)(*DAT_0116e390 + 0xc))();
    if (piStack_2c != (int *)0x0) {
      uStack_8c = 0x408fce;
      FUN_00452f30();
      uStack_8c = 0x408fd9;
      cVar2 = (**(code **)(*DAT_0116f628 + 0x10))();
      if (cVar2 == '\0') goto LAB_004093d1;
      puStack_38 = *(undefined **)(_DAT_01174d94 + 0x148);
      uStack_8c = 0xd29914;
      puStack_30 = (undefined4 *)0x4887;
      ppuStack_90 = (undefined4 **)0x409005;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      ppuStack_90 = &puStack_30;
      puStack_94 = auStack_70;
      iStack_78 = 0xd;
      puStack_98 = (undefined4 *)0x40901f;
      piVar5 = (int *)(**(code **)(*DAT_011df15c + 0x10))();
      cStack_25 = *piVar5 != 0x4887;
      iStack_78 = 0xffffffff;
      puStack_98 = (undefined4 *)0x409031;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      ppuStack_9c = (undefined1 **)puStack_38;
      if (cStack_25 != '\0') {
        puStack_98 = (undefined4 *)0xd2991c;
        puStack_30 = (undefined4 *)0x4887;
        ppuStack_9c = (undefined1 **)0x409048;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
        ppuStack_9c = (undefined1 **)&puStack_30;
        puStack_a0 = auStack_70;
        iStack_78 = 0xe;
        puStack_a4 = (undefined4 *)0x409062;
        puVar7 = (undefined4 *)(**(code **)(*DAT_011df15c + 0x10))();
        puVar1 = (undefined *)*puVar7;
        iStack_78 = 0xffffffff;
        puStack_a4 = (undefined4 *)0x409070;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        ppuStack_9c = (undefined1 **)puVar1;
      }
      puStack_98 = (undefined4 *)0x0;
      puStack_a0 = (undefined4 *)(_DAT_01174d94 + 300);
      puStack_a4 = (undefined4 *)0x40908b;
      cStack_26 = (**(code **)(*piStack_2c + 0x1c))();
LAB_004095a6:
      if (cStack_26 == '\0') goto LAB_004095b0;
    }
    goto LAB_004093c1;
  }
  ppuStack_84 = (undefined4 **)0xd29924;
  uStack_88 = 0x4090a1;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
  uStack_88 = 2;
  uStack_8c = _DAT_00d3a724;
  puStack_98 = auStack_70;
  ppuStack_90 = _DAT_00d3a700;
  puStack_94 = &DAT_0116e390;
  iStack_78 = 0xf;
  ppuStack_9c = (undefined1 **)0x4090c7;
  uStack_88 = FUN_004065fc();
  iStack_78._0_1_ = 0x10;
  uStack_8c = 0x4090d7;
  (**(code **)(*DAT_011df160 + 0x40))();
  iStack_78 = CONCAT31(iStack_78._1_3_,0xf);
  uStack_8c = 0x4090e4;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  iStack_78 = 0xffffffff;
  uStack_8c = 0x4090f0;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  uStack_8c = 0x4090fb;
  cVar2 = (**(code **)(*DAT_0116e390 + 0x14))();
  if (cVar2 == '\0') goto LAB_004093d1;
  uStack_8c = 0x40910e;
  FUN_00452f30();
  uStack_8c = 0x409119;
  cVar2 = (**(code **)(*DAT_0116f628 + 0x10))();
  if (cVar2 == '\0') goto LAB_004093d1;
  uStack_8c = 0xd2992c;
  ppuStack_90 = (undefined4 **)0x40912f;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
  ppuStack_90 = (undefined4 **)&UNK_00d26521;
  iStack_78 = 0x11;
  puStack_94 = (undefined4 *)0x409144;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
  puStack_94 = auStack_54;
  puStack_98 = auStack_70;
  iStack_78._0_1_ = 0x12;
  ppuStack_9c = (undefined1 **)0x40915b;
  FUN_0048483a();
  iStack_78 = CONCAT31(iStack_78._1_3_,0x11);
  puStack_94 = (undefined4 *)0x409168;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  iStack_78 = 0xffffffff;
  puStack_94 = (undefined4 *)0x409174;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  puStack_94 = _DAT_00d3a708;
  puStack_98 = (undefined4 *)0x409185;
  piStack_74 = (int *)(**(code **)(*DAT_0116e390 + 0xc))();
  if ((piStack_74 == (int *)0x0) || (param_1 != '\0')) {
LAB_004093c1:
    *(undefined1 *)(extraout_ECX + 0xb7) = 1;
  }
  else {
    uStack_8c = 0xd29934;
    ppuStack_90 = (undefined4 **)0x4091a8;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    ppuStack_90 = (undefined4 **)0xd29940;
    iStack_78 = 0x13;
    puStack_94 = (undefined4 *)0x4091bd;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_94 = auStack_54;
    puStack_98 = auStack_70;
    iStack_78._0_1_ = 0x14;
    ppuStack_9c = (undefined1 **)0x4091d4;
    puStack_30 = (undefined4 *)(**(code **)(*DAT_011df15c + 0x40))();
    iStack_78 = CONCAT31(iStack_78._1_3_,0x13);
    ppuStack_9c = (undefined1 **)0x4091e4;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    iStack_78 = 0xffffffff;
    ppuStack_9c = (undefined1 **)0x4091f0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    ppuStack_9c = (undefined1 **)&UNK_00d26522;
    puStack_a0 = (undefined4 *)0x4091fe;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_a0 = (undefined4 *)0xd29950;
    iStack_78 = 0x15;
    puStack_a4 = (undefined4 *)0x409213;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_a4 = &uStack_cc;
    puStack_a8 = auStack_e8;
    iStack_78._0_1_ = 0x16;
    uStack_ac = 0x40922a;
    ppuStack_84 = (undefined4 **)(**(code **)(*DAT_011df15c + 0x40))();
    iStack_78 = CONCAT31(iStack_78._1_3_,0x15);
    uStack_ac = 0x40923a;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    iStack_78 = 0xffffffff;
    uStack_ac = 0x409246;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    uStack_ac = 0xd2995c;
    piStack_2c = (int *)0x4887;
    ppiStack_b0 = (int **)0x40925b;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    ppiStack_b0 = &piStack_2c;
    ppuStack_b4 = &puStack_a0;
    iStack_78 = 0x17;
    uStack_b8 = 0x409275;
    puVar7 = (undefined4 *)(**(code **)(*DAT_011df15c + 0x10))();
    piStack_34 = (int *)*puVar7;
    iStack_78 = 0xffffffff;
    uStack_b8 = 0x409286;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    uStack_b8 = 0xd29964;
    ppuStack_bc = (undefined4 **)0x409294;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    ppuStack_bc = &puStack_a0;
    iStack_78 = 0x18;
    piStack_c0 = (int *)0x4092aa;
    piVar5 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
    iStack_78 = 0xffffffff;
    piStack_c0 = (int *)0x4092b8;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    if (piVar5 == (int *)0x0) {
      piStack_2c = (int *)((uint)piStack_2c & 0xffffff00);
    }
    else {
      piStack_c0 = (int *)0x4092c6;
      uVar3 = (**(code **)(*piVar5 + 0xcc))();
      piStack_2c = (int *)CONCAT31(piStack_2c._1_3_,uVar3);
    }
    if (DAT_011df15c == (int *)0x0) {
      cStack_26 = '\x01';
    }
    else {
      piStack_c0 = (int *)0xd29974;
      cStack_25 = '\x01';
      pcStack_c4 = (char *)0x4092ea;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      pcStack_c4 = &cStack_25;
      ppuStack_c8 = &puStack_a0;
      iStack_78 = 0x19;
      puStack_38 = (undefined *)0x1;
      uStack_cc = 0x40930b;
      pcVar6 = (char *)(**(code **)(*DAT_011df15c + 0x50))();
      cStack_26 = *pcVar6;
    }
    iStack_78 = 0xffffffff;
    if (((uint)puStack_38 & 1) != 0) {
      piStack_c0 = (int *)0x409328;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    if (cStack_26 == '\0') {
      piStack_2c = (int *)((uint)piStack_2c & 0xffffff00);
    }
    piStack_c0 = piStack_2c;
    pcStack_c4 = _DAT_00d2b0b0;
    ppuStack_c8 = ppuStack_84;
    uStack_cc = piStack_34;
    puStack_d0 = puStack_30;
    uStack_d4 = 0x409350;
    piStack_34 = (int *)(**(code **)(*piStack_74 + 0x1c))();
    if (piStack_34 == (int *)0x1) {
      uStack_8c = 0xd29980;
      ppuStack_90 = (undefined4 **)0x40936a;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      ppuStack_90 = &puStack_a0;
      iStack_78 = 0x1a;
      puStack_94 = (undefined4 *)0x409380;
      piVar5 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
      iStack_78 = 0xffffffff;
      puStack_94 = (undefined4 *)0x40938e;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      puStack_94 = (undefined4 *)&UNK_00d26523;
      puStack_98 = (undefined4 *)0x40939c;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      puStack_98 = &uStack_cc;
      iStack_78 = 0x1e;
      ppuStack_9c = (undefined1 **)0x4093b1;
      (**(code **)(*piVar5 + 0x16c))();
      iStack_78 = 0xffffffff;
      ppuStack_9c = (undefined1 **)0x4093bd;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      cStack_26 = '\x01';
      goto LAB_004093c1;
    }
    cStack_26 = '\0';
    uStack_8c = 0x4093f9;
    cVar2 = FUN_0046659c();
    if (cVar2 == '\0') {
      uStack_8c = 0xd29afc;
      ppuStack_90 = (undefined4 **)0x40940f;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      ppuStack_90 = &puStack_a0;
      iStack_78 = 0x25;
      puStack_94 = (undefined4 *)0x409425;
      piVar5 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
      iStack_78 = 0xffffffff;
      puStack_94 = (undefined4 *)0x409433;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      switch(piStack_34) {
      case (int *)0x2:
        puStack_94 = (undefined4 *)0xb;
        break;
      case (int *)0x3:
        puStack_94 = (undefined4 *)0xc;
        break;
      case (int *)0x4:
        puStack_94 = (undefined4 *)0x8;
        break;
      case (int *)0x5:
        puStack_94 = (undefined4 *)0x9;
        break;
      case (int *)0x6:
        puStack_94 = (undefined4 *)0xd;
        break;
      case (int *)0x7:
        puStack_94 = (undefined4 *)0xe;
        break;
      case (int *)0x8:
        puStack_94 = (undefined4 *)0x409478;
        puStack_94 = (undefined4 *)(**(code **)(*piVar5 + 0x32c))();
        puStack_98 = (undefined4 *)0x409482;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z();
        puStack_98 = (undefined4 *)0xd29c24;
        iStack_78 = 0x2c;
        ppuStack_9c = (undefined1 **)0x40949a;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
        ppuStack_9c = (undefined1 **)auStack_120;
        iStack_78._0_1_ = 0x2d;
        puStack_a0 = (undefined4 *)0x4094b0;
        piStack_34 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
        iStack_78._0_1_ = 0x2c;
        puStack_a0 = (undefined4 *)0x4094c3;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        puStack_a0 = auStack_24;
        puStack_a4 = (undefined4 *)0x4094cf;
        iVar8 = (**(code **)(*piStack_34 + 0x2c))();
        if (iVar8 == 0) {
          puStack_a4 = (undefined4 *)0xd29c2c;
          puStack_a8 = (undefined1 *)0x4094f7;
          __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
          iStack_78._0_1_ = 0x2e;
          puStack_a8 = (undefined1 *)0x409509;
          iVar8 = FUN_0085945a();
          cStack_25 = '\x01' - (iVar8 != 0);
          iStack_78._0_1_ = 0x2c;
          puStack_a8 = (undefined1 *)0x409522;
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
          if (cStack_25 == '\0') {
            puStack_a8 = (undefined1 *)0xd29c38;
            uStack_ac = 0x40953d;
            __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
            iStack_78._0_1_ = 0x2f;
            uStack_ac = 0x40954f;
            iVar8 = FUN_0085945a();
            cStack_25 = '\x01' - (iVar8 != 0);
            iStack_78._0_1_ = 0x2c;
            uStack_ac = 0x409568;
            __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
            if (cStack_25 == '\0') {
              puStack_a8 = (undefined1 *)0x1e;
            }
            else {
              puStack_a8 = (undefined1 *)0x1b;
            }
          }
          else {
            puStack_a8 = (undefined1 *)0x1a;
          }
          uStack_ac = 0x40957e;
          (**(code **)(*piVar5 + 0xcc))();
        }
        else {
          puStack_a4 = puStack_30;
          puStack_a8 = (undefined1 *)auStack_24;
          uStack_ac = 0x4094e1;
          FUN_00408a43();
        }
        iStack_78 = 0xffffffff;
        puStack_a4 = (undefined4 *)0x40958a;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        goto LAB_004095b0;
      case (int *)0x9:
        puStack_94 = (undefined4 *)0x2;
        break;
      case (int *)0xa:
        puStack_94 = (undefined4 *)0x1f;
        break;
      default:
        puStack_94 = (undefined4 *)0xf;
        puStack_98 = (undefined4 *)0x4095a6;
        (**(code **)(*piVar5 + 0xcc))();
        goto LAB_004095a6;
      }
      puStack_98 = (undefined4 *)0x409455;
      (**(code **)(*piVar5 + 0xcc))();
    }
LAB_004095b0:
    uStack_8c = 0;
    ppuStack_90 = (undefined4 **)0x4095b9;
    FUN_00407b3a();
  }
  *(char *)(extraout_ECX + 0xb6) = cStack_26;
LAB_004093d1:
  ExceptionList = puStack_80;
  puStack_7c = (undefined4 *)0x4093e9;
  FUN_008adf18();
  return;
}


