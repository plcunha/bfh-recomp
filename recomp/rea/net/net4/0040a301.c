// 0040a301 FUN_0040a301 [[0040a301, 0040a614]]

void FUN_0040a301(undefined1 *param_1)

{
  char cVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  undefined1 auStack_fc [28];
  undefined1 auStack_e0 [28];
  undefined1 auStack_c4 [8];
  undefined4 uStack_bc;
  undefined1 *puStack_b8;
  undefined4 uStack_b4;
  undefined1 *puStack_b0;
  undefined1 *puStack_ac;
  undefined4 **ppuStack_a8;
  undefined4 **ppuStack_a4;
  undefined1 *puStack_a0;
  undefined4 uStack_9c;
  undefined4 **ppuStack_98;
  undefined4 uStack_94;
  undefined4 **ppuStack_90;
  undefined4 **ppuStack_8c;
  undefined4 uStack_88;
  undefined4 *puStack_84;
  undefined4 uStack_80;
  undefined4 *puStack_7c;
  undefined1 *puStack_78;
  undefined4 uStack_74;
  undefined4 *puStack_70;
  char *pcStack_6c;
  undefined4 uStack_68;
  undefined4 auStack_64 [3];
  undefined4 uStack_58;
  char cStack_41;
  undefined1 auStack_40 [28];
  undefined1 auStack_24 [28];
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)auStack_64;
  auStack_64[0] = 0x8c;
  uStack_68 = 0x40a322;
  FUN_008adf27();
  uStack_68 = 0x40a32d;
  cVar1 = FUN_0046659c();
  if (cVar1 == '\0') {
    uStack_68 = 0;
    pcStack_6c = (char *)0x40a343;
    FUN_00407b3a();
    uStack_68 = 0x40a34b;
    FUN_00406c35();
    uStack_68 = 0xd28a64;
    cStack_41 = '\0';
    pcStack_6c = (char *)0x40a35c;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    pcStack_6c = &cStack_41;
    uStack_68 = 0;
    uStack_74 = 0x40a372;
    puStack_70 = auStack_64;
    (**(code **)(*DAT_011df15c + 0x54))();
    uStack_68 = 0xffffffff;
    uStack_74 = 0x40a37f;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    uStack_74 = 0xd28a70;
    puStack_78 = (undefined1 *)0x40a38d;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_78 = param_1;
    uStack_68 = 1;
    uStack_80 = 0x40a3a4;
    puStack_7c = auStack_64;
    (**(code **)(*DAT_011df15c + 0x44))();
    uStack_68 = 0xffffffff;
    uStack_80 = 0x40a3b1;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    uStack_68 = 0x40a3b6;
    cVar1 = FUN_0046659c();
    if (cVar1 == '\0') {
      uStack_68 = 0xd28a80;
      pcStack_6c = (char *)0x40a3cc;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      uStack_68 = 2;
      puStack_70 = (undefined4 *)0x40a3e2;
      pcStack_6c = (char *)auStack_64;
      piVar2 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
      uStack_68 = 0xffffffff;
      puStack_70 = (undefined4 *)0x40a3f1;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      if (piVar2 != (int *)0x0) {
        puStack_70 = (undefined4 *)param_1;
        uStack_74 = 0x40a400;
        (**(code **)(*piVar2 + 0x244))();
      }
      puStack_70 = (undefined4 *)auStack_40;
      uStack_74 = 0x40a40e;
      (**(code **)(*piVar2 + 0x168))();
      uStack_74 = 0xd28a8c;
      uStack_68 = 3;
      puStack_78 = (undefined1 *)0x40a423;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      puStack_78 = auStack_40;
      uStack_68._0_1_ = 4;
      uStack_80 = 0x40a43a;
      puStack_7c = auStack_64;
      (**(code **)(*DAT_011df15c + 0x44))();
      uStack_68._0_1_ = 3;
      uStack_80 = 0x40a447;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      uStack_80 = 0xd28a98;
      puStack_84 = (undefined4 *)0x40a455;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      uStack_68._0_1_ = 5;
      uStack_88 = 0x40a468;
      puStack_84 = auStack_64;
      piVar2 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
      uStack_68._0_1_ = 3;
      uStack_88 = 0x40a477;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      uStack_88 = 0xd28b3c;
      ppuStack_8c = (undefined4 **)0x40a485;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      ppuStack_8c = &ppuStack_a8;
      uStack_68._0_1_ = 9;
      ppuStack_90 = (undefined4 **)0x40a498;
      piVar3 = (int *)(**(code **)(*DAT_011df160 + 0x48))();
      uStack_68._0_1_ = 3;
      ppuStack_90 = (undefined4 **)0x40a4a7;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      ppuStack_90 = (undefined4 **)0x40a4b0;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      ppuStack_90 = &ppuStack_8c;
      uStack_68._0_1_ = 0xd;
      uStack_94 = 0x40a4c2;
      uStack_94 = (**(code **)(*piVar2 + 0xb8))();
      uStack_68._0_1_ = 0xe;
      ppuStack_98 = (undefined4 **)0x40a4d0;
      __4__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAEAAV01_ABV01__Z();
      uStack_68._0_1_ = 0xd;
      ppuStack_98 = (undefined4 **)0x40a4dd;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      ppuStack_98 = &ppuStack_8c;
      uStack_9c = 0x40a4e8;
      iVar4 = (**(code **)(*piVar3 + 0x38))();
      iVar4 = *(int *)(iVar4 + 0x14);
      uStack_9c = 0x40a4f7;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      if (iVar4 == 0) {
        uStack_9c = 0xd28bd4;
        puStack_a0 = (undefined1 *)0x40a509;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
        puStack_a0 = auStack_24;
        ppuStack_a4 = &ppuStack_a8;
        uStack_68 = CONCAT31(uStack_68._1_3_,0xf);
        ppuStack_a8 = (undefined4 **)0x40a520;
        (**(code **)(*DAT_011df15c + 0x44))();
      }
      else {
        uStack_9c = 0xd28be8;
        puStack_a0 = (undefined1 *)0x40a536;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
        puStack_a0 = auStack_fc;
        uStack_68._0_1_ = 0x10;
        ppuStack_a4 = (undefined4 **)0x40a548;
        ppuStack_a8 = (undefined4 **)(**(code **)(*piVar3 + 0x38))();
        ppuStack_a4 = (undefined4 **)0xd28be4;
        puStack_ac = auStack_c4;
        uStack_68._0_1_ = 0x11;
        puStack_b0 = (undefined1 *)0x40a55c;
        uStack_b4 = ____HDU__char_traits_D_std__V__allocator_D_1__std__YA_AV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_ABV10_PBD_Z
                              ();
        puStack_b0 = auStack_24;
        puStack_b8 = auStack_e0;
        uStack_68._0_1_ = 0x12;
        uStack_bc = 0x40a56f;
        ppuStack_a4 = (undefined4 **)
                      ____HDU__char_traits_D_std__V__allocator_D_1__std__YA_AV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0_ABV10_0_Z
                                ();
        ppuStack_a8 = &ppuStack_8c;
        uStack_68._0_1_ = 0x13;
        puStack_ac = (undefined1 *)0x40a586;
        (**(code **)(*DAT_011df15c + 0x44))();
        uStack_68._0_1_ = 0x12;
        puStack_ac = (undefined1 *)0x40a593;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        uStack_68._0_1_ = 0x11;
        puStack_ac = (undefined1 *)0x40a5a0;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        uStack_68 = CONCAT31(uStack_68._1_3_,0x10);
        puStack_ac = (undefined1 *)0x40a5b0;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      uStack_68._0_1_ = 0xd;
      ppuStack_a8 = (undefined4 **)0x40a5bd;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      uStack_68 = CONCAT31(uStack_68._1_3_,3);
      ppuStack_a8 = (undefined4 **)0x40a5ca;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      uStack_68 = 0xffffffff;
      ppuStack_a8 = (undefined4 **)0x40a5d7;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    uStack_68 = 0;
    pcStack_6c = (char *)0x0;
    puStack_70 = (void *)0x40a5e3;
    cStack_41 = FUN_00408d3b();
    if (cStack_41 == '\0') {
      uStack_68 = 0;
      pcStack_6c = (char *)0x40a5f3;
      FUN_004074b4();
    }
  }
  ExceptionList = puStack_70;
  uStack_58 = 0x40a60e;
  FUN_008adf18();
  return;
}


