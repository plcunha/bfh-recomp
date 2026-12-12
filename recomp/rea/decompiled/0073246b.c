// 0073246b FUN_0073246b [[0073246b, 00732f05]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_0073246b(void)

{
  int *piVar1;
  float fVar2;
  char cVar3;
  int iVar4;
  undefined4 *puVar5;
  int iVar6;
  uint *puVar7;
  int extraout_ECX;
  int iVar8;
  int iVar9;
  int unaff_EBP;
  uint uVar10;
  float10 fVar11;
  undefined8 uVar12;
  undefined4 uVar13;
  undefined4 uVar14;
  
  FUN_008adf27(0x70);
  *(int *)(unaff_EBP + -0x14) = extraout_ECX;
  iVar9 = *(int *)(unaff_EBP + 8);
  if (*(char *)(extraout_ECX + 0x70) == '\0') {
    *(undefined4 *)(unaff_EBP + -0x20) = 0;
    FUN_00813f05(unaff_EBP + -0x20,1);
    if (*(int *)(iVar9 + 0x38) == 1) {
      uVar14 = *(undefined4 *)(iVar9 + 0x10);
    }
    else {
      uVar14 = *(undefined4 *)(iVar9 + 0x14);
    }
    *(undefined4 *)(extraout_ECX + 0x34) = uVar14;
    *(undefined4 *)(extraout_ECX + 0x3c) = *(undefined4 *)(extraout_ECX + 0x2c);
    uVar12 = FUN_00731ffb(*(undefined4 *)(extraout_ECX + 0x2c));
    iVar8 = (int)((ulonglong)uVar12 >> 0x20);
    iVar6 = (int)uVar12;
    iVar4 = *(int *)(iVar8 + 0x2cc);
    *(int *)(unaff_EBP + -0x20) = iVar4;
    if (((iVar4 == 0) || (*(char *)(iVar4 + 0x1d) == '\0')) ||
       (cVar3 = (**(code **)(*(int *)(iVar8 + 0x194) + 0x18))(0), cVar3 == '\0')) {
      *(uint *)(unaff_EBP + 0x10) = *(uint *)(unaff_EBP + 0x10) & 0xfffeffff;
    }
    else {
      *(undefined4 *)(unaff_EBP + 0x10) = 0x10040;
    }
    FUN_00813f05(unaff_EBP + 0x10,0x17);
    *(int *)(unaff_EBP + -0x2c) = unaff_EBP + 0x10;
    iVar4 = *(int *)(*(int *)(extraout_ECX + 0x48) + 0x44);
    *(int *)(unaff_EBP + -0x28) = iVar9;
    if (iVar4 != 0) {
      FUN_00731e96(0x40,*(undefined4 *)(iVar6 + 0x5c),8);
      FUN_00731e96(0x40,*(undefined4 *)(iVar6 + 100),1);
      FUN_00731e96(0x80,*(undefined4 *)(iVar6 + 0x60),4);
    }
    if (*(int *)(*(int *)(extraout_ECX + 0x48) + 0x94) != 0) {
      func_0x00735f08(0x200000,*(undefined4 *)(iVar6 + 0xb8),5,_DAT_00d2b0b0);
    }
    func_0x00731f17(0x400000,*(undefined1 *)(iVar6 + 0xbc));
    func_0x00735f9d(0x20,*(undefined4 *)(iVar6 + 0x54),0,6);
    func_0x00735f9d(0x20,*(undefined4 *)(iVar6 + 0x58),0,6);
    piVar1 = _DAT_011d8368;
    iVar4 = extraout_ECX;
    if ((*(uint *)(unaff_EBP + 0x10) & 0x10000) == 0) {
      *(undefined4 *)(unaff_EBP + -0x44) = 0;
      *(undefined4 *)(unaff_EBP + -0x40) = 0;
      *(undefined4 *)(unaff_EBP + -0x3c) = 0;
      fVar11 = (float10)(**(code **)(*piVar1 + 0x80))
                                  (*(undefined4 *)(iVar6 + 8),*(undefined4 *)(iVar6 + 0x10),
                                   unaff_EBP + -0x44,unaff_EBP + -0xd);
      *(float *)(unaff_EBP + -0x20) = (float)fVar11;
      *(float *)(unaff_EBP + -0x1c) = *(float *)(iVar6 + 0xc) - *(float *)(unaff_EBP + -0x20);
      *(undefined4 *)(unaff_EBP + -0x20) = _DAT_00d2b0e8;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e19980);
      iVar9 = *_DAT_011df15c;
      *(undefined4 *)(unaff_EBP + -4) = 5;
      puVar5 = (undefined4 *)(**(code **)(iVar9 + 0x20))(unaff_EBP + -0x60,unaff_EBP + -0x20);
      uVar14 = *puVar5;
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      *(undefined4 *)(unaff_EBP + -0x18) = uVar14;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      fVar2 = *(float *)(unaff_EBP + -0x18);
      *(undefined1 *)(unaff_EBP + -0x18) = 1;
      if (fVar2 <= *(float *)(unaff_EBP + -0x1c)) {
        *(undefined1 *)(unaff_EBP + -0x18) = 0;
      }
      FUN_0058ed1d(*(undefined4 *)(unaff_EBP + -0x18));
      if (*(char *)(unaff_EBP + -0x18) == '\0') {
        func_0x00735eba(1,iVar6 + 8,_DAT_00e18ce0);
      }
      else {
        func_0x00735ee1();
      }
      *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(iVar6 + 0x18);
      if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x14)) {
        *(float *)(unaff_EBP + -0x20) = ABS(*(float *)(unaff_EBP + -0x20));
        if (_DAT_00e18ce0 <= *(float *)(unaff_EBP + -0x20)) {
          *(undefined4 *)(unaff_EBP + -0x20) = 0;
          FUN_00813f05(unaff_EBP + -0x20,1);
          func_0x00731ec1(0x100,iVar6 + 0x14,0x11d39ec,_DAT_00e18ce0);
        }
        else {
          *(undefined4 *)(unaff_EBP + -0x20) = 1;
          FUN_00813f05(unaff_EBP + -0x20,1);
          func_0x00731eec(0x100,iVar6 + 0x14,0x11d39ec,_DAT_00e18ce0);
        }
        func_0x00731ec1(0x200,iVar6 + 0x20,0x11d39ec,_DAT_00e18cdc);
        func_0x00731ec1(0x400,iVar6 + 0x2c,0x11d39ec,_DAT_00e18cdc);
        func_0x00731ec1(0x80000,iVar6 + 0x38,0x11d39ec,_DAT_00e18ce0);
      }
      else {
        *(float *)(unaff_EBP + -0x20) = ABS(*(float *)(unaff_EBP + -0x20));
        if (_DAT_00e18ce0 <= *(float *)(unaff_EBP + -0x20)) {
          *(undefined4 *)(unaff_EBP + -0x20) = 0;
          FUN_00813f05(unaff_EBP + -0x20,1);
          func_0x00731ec1(0x100,iVar6 + 0x14,0x11d39ec,_DAT_00e1a23c);
        }
        else {
          *(undefined4 *)(unaff_EBP + -0x20) = 1;
          FUN_00813f05(unaff_EBP + -0x20,1);
          func_0x00731eec(0x100,iVar6 + 0x14,0x11d39ec,_DAT_00e1a23c);
        }
      }
      if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x14)) {
        *(undefined4 *)(unaff_EBP + -0x24) = 0x20;
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e19998);
        iVar9 = *_DAT_011df15c;
        *(undefined4 *)(unaff_EBP + -4) = 6;
        puVar7 = (uint *)(**(code **)(iVar9 + 0x30))(unaff_EBP + -0x7c,unaff_EBP + -0x24);
        uVar10 = *puVar7;
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        if ((uVar10 < 0xc) || (0x20 < uVar10)) {
          uVar10 = 0x20;
        }
        FUN_0058f57e(uVar10,0xc,0x20);
        func_0x00735ff7(2,*(undefined4 *)(iVar6 + 0x44),uVar10,_DAT_00dcadf8);
        func_0x00735ff7(4,*(undefined4 *)(iVar6 + 0x48),uVar10,_DAT_00d4a2d0);
        func_0x00735ff7(8,*(undefined4 *)(iVar6 + 0x4c),uVar10,_DAT_00dcae18);
        func_0x00735ff7(0x10,*(undefined4 *)(iVar6 + 0x50),uVar10,_DAT_00dcae18);
        iVar4 = *(int *)(unaff_EBP + -0x14);
      }
      else {
        func_0x00735ff7(2,*(undefined4 *)(iVar6 + 0x44),0xc,_DAT_00dcadf8);
        func_0x00735ff7(4,*(undefined4 *)(iVar6 + 0x48),0xc,_DAT_00d4a2d0);
        func_0x00735ff7(8,*(undefined4 *)(iVar6 + 0x4c),0xc,_DAT_00dcae18);
        func_0x00735ff7(0x10,*(undefined4 *)(iVar6 + 0x50),0xc,_DAT_00d4a2d0);
      }
      *(undefined4 *)(unaff_EBP + -0x14) = 0;
      puVar5 = (undefined4 *)(iVar6 + 0x9c);
      do {
        FUN_0058f57e(puVar5[-3],0,3);
        FUN_0058f57e(*puVar5,0,1);
        FUN_0058ed1d(*(undefined1 *)(iVar6 + 0x8b + *(int *)(unaff_EBP + -0x14)));
        *(int *)(unaff_EBP + -0x14) = *(int *)(unaff_EBP + -0x14) + 1;
        puVar5 = puVar5 + 1;
      } while (*(int *)(unaff_EBP + -0x14) < 3);
      FUN_0058ed1d(*(undefined1 *)(iVar6 + 0x89));
      FUN_0058ed1d(*(undefined1 *)(iVar6 + 0x8a));
      func_0x00735ff7(0x800,*(undefined4 *)(iVar6 + 0x68),10,_DAT_00d6fb54);
      func_0x00735ff7(0x1000,*(undefined4 *)(iVar6 + 0x6c),10,_DAT_00d6fb54);
      FUN_0058ed1d(*(undefined1 *)(iVar6 + 0xb0));
      if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x14)) {
        func_0x00735f08(0x8000,*(undefined4 *)(iVar6 + 0x84),7,0x3f800000);
        func_0x00731f17(0x8000,*(undefined1 *)(iVar6 + 0x88));
      }
      else {
        func_0x00735f08(0x8000,*(undefined4 *)(iVar6 + 0x84),5,0x3f800000);
      }
      puVar5 = (undefined4 *)(iVar6 + 0x70);
      *(undefined4 *)(unaff_EBP + -0x18) = 3;
      do {
        uVar13 = 1;
        uVar14 = (**(code **)(*(int *)(*(int *)(*(int *)(iVar4 + 0x48) + 0x24) + 0x2a4) + 0x10))(1);
        FUN_00735fc4(0x2000,*puVar5,0xffffffff,uVar14,uVar13);
        puVar5 = puVar5 + 1;
        piVar1 = (int *)(unaff_EBP + -0x18);
        *piVar1 = *piVar1 + -1;
      } while (*piVar1 != 0);
      FUN_00731e96(0x4000,*(undefined4 *)(iVar6 + 0x7c),2);
      if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x14)) {
        func_0x00735ff7(0x40000,*(undefined4 *)(iVar6 + 0x80),7,0x3f800000);
      }
      cVar3 = func_0x00735f9d(0x20000,*(int *)(iVar6 + 0xa8),0,0xff);
      if ((cVar3 != '\0') && (*(int *)(iVar6 + 0xa8) != 0)) {
        FUN_00593e4e(*(undefined4 *)(iVar6 + 0xac),0xc);
      }
      func_0x00735f9d(0x100000,*(undefined4 *)(iVar6 + 0xb4),0,0xf);
      iVar9 = *(int *)(unaff_EBP + 8);
    }
    else {
      FUN_0087c1e6(iVar9);
    }
    if (*(char *)(iVar9 + 0x20) == '\0') {
      if (*(int *)(iVar9 + 0x38) == 1) {
        iVar9 = *(int *)(iVar9 + 0x10);
      }
      else {
        iVar9 = *(int *)(iVar9 + 0x14);
      }
      iVar9 = iVar9 - *(int *)(iVar4 + 0x34);
      goto LAB_00732ef6;
    }
  }
  else {
    *(undefined4 *)(unaff_EBP + -0x18) = 1;
    FUN_00813f05(unaff_EBP + -0x18,1);
    if (*(int *)(iVar9 + 0x38) == 1) {
      uVar14 = *(undefined4 *)(iVar9 + 0x10);
    }
    else {
      uVar14 = *(undefined4 *)(iVar9 + 0x14);
    }
    *(undefined4 *)(extraout_ECX + 0x34) = uVar14;
    *(undefined4 *)(extraout_ECX + 0x3c) = *(undefined4 *)(extraout_ECX + 0x2c);
    iVar4 = FUN_00731ffb(*(undefined4 *)(extraout_ECX + 0x2c));
    if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x14)) {
      uVar14 = 0x14;
    }
    else {
      *(char *)(unaff_EBP + -0x18) = '\x01' - ((*(uint *)(unaff_EBP + 0x10) & 0xff80) != 0);
      FUN_0058ed1d(*(undefined4 *)(unaff_EBP + -0x18));
      if (*(char *)(unaff_EBP + -0x18) == '\0') {
        uVar14 = 0x10;
      }
      else {
        uVar14 = 7;
      }
    }
    FUN_00813f05(unaff_EBP + 0x10,uVar14);
    *(int *)(unaff_EBP + -0x2c) = unaff_EBP + 0x10;
    iVar6 = *(int *)(*(int *)(extraout_ECX + 0x48) + 0x44);
    *(int *)(unaff_EBP + -0x28) = iVar9;
    if (iVar6 != 0) {
      FUN_00731e96(0x100,*(undefined4 *)(iVar4 + 0x5c),8);
      FUN_00731e96(0x100,*(undefined4 *)(iVar4 + 100),1);
    }
    if (*(int *)(*(int *)(extraout_ECX + 0x48) + 0x94) != 0) {
      func_0x00735f08(0x4000,*(undefined4 *)(iVar4 + 0xb8),5,_DAT_00d2b0b0);
    }
    func_0x00731f17(0x8000,*(undefined1 *)(iVar4 + 0xbc));
    func_0x00735f9d(0x200,*(undefined4 *)(iVar4 + 0x54),0,6);
    func_0x00735f9d(0x200,*(undefined4 *)(iVar4 + 0x58),0,6);
    piVar1 = _DAT_011d8368;
    *(undefined4 *)(unaff_EBP + -0x38) = 0;
    *(undefined4 *)(unaff_EBP + -0x34) = 0;
    *(undefined4 *)(unaff_EBP + -0x30) = 0;
    fVar11 = (float10)(**(code **)(*piVar1 + 0x80))
                                (*(undefined4 *)(iVar4 + 8),*(undefined4 *)(iVar4 + 0x10),
                                 unaff_EBP + -0x38,unaff_EBP + 0xb);
    *(float *)(unaff_EBP + -0x18) = (float)fVar11;
    *(float *)(unaff_EBP + -0x1c) = *(float *)(iVar4 + 0xc) - *(float *)(unaff_EBP + -0x18);
    *(undefined4 *)(unaff_EBP + -0x18) = _DAT_00d2b0e8;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e198e8);
    iVar6 = *_DAT_011df15c;
    *(undefined4 *)(unaff_EBP + -4) = 2;
    puVar5 = (undefined4 *)(**(code **)(iVar6 + 0x20))(unaff_EBP + -0x60,unaff_EBP + -0x18);
    uVar14 = *puVar5;
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    *(undefined4 *)(unaff_EBP + -0x20) = uVar14;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined1 *)(unaff_EBP + -0x18) = 1;
    if (*(float *)(unaff_EBP + -0x20) <= *(float *)(unaff_EBP + -0x1c)) {
      *(undefined1 *)(unaff_EBP + -0x18) = 0;
    }
    FUN_0058ed1d(*(undefined4 *)(unaff_EBP + -0x18));
    if (*(char *)(unaff_EBP + -0x18) == '\0') {
      func_0x00735eba(1,(undefined4 *)(iVar4 + 8),_DAT_00e18ce0);
    }
    else {
      func_0x00735ee1();
    }
    if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x14)) {
      func_0x0073229c(iVar9,*(undefined4 *)(unaff_EBP + 0x10),*(int *)(unaff_EBP + 0x14),iVar4,
                      unaff_EBP + -0x2c);
    }
    else {
      func_0x00735ff7(2,*(undefined4 *)(iVar4 + 0x44),0xc,_DAT_00dcadf8);
      func_0x00735ff7(4,*(undefined4 *)(iVar4 + 0x48),0xc,_DAT_00d4a2d0);
      func_0x00735ff7(8,*(undefined4 *)(iVar4 + 0x4c),0xc,_DAT_00dcae18);
      func_0x00735ff7(0x10,*(undefined4 *)(iVar4 + 0x50),0xc,_DAT_00d4a2d0);
    }
    *(undefined4 *)(unaff_EBP + 0x14) = 0;
    puVar5 = (undefined4 *)(iVar4 + 0x9c);
    do {
      FUN_0058f57e(puVar5[-3],0,3);
      FUN_0058f57e(*puVar5,0,1);
      FUN_0058ed1d(*(undefined1 *)(iVar4 + 0x8b + *(int *)(unaff_EBP + 0x14)));
      *(int *)(unaff_EBP + 0x14) = *(int *)(unaff_EBP + 0x14) + 1;
      puVar5 = puVar5 + 1;
    } while (*(int *)(unaff_EBP + 0x14) < 3);
    FUN_0058ed1d(*(undefined1 *)(iVar4 + 0x89));
    FUN_0058ed1d(*(undefined1 *)(iVar4 + 0x8a));
    func_0x00735ff7(0x20,*(undefined4 *)(iVar4 + 0x68),10,_DAT_00d6fb54);
    func_0x00735ff7(0x40,*(undefined4 *)(iVar4 + 0x6c),10,_DAT_00d6fb54);
    FUN_0058ed1d(*(undefined1 *)(iVar4 + 0xb0));
    puVar5 = (undefined4 *)(iVar4 + 0x70);
    *(undefined4 *)(unaff_EBP + 0x14) = 3;
    do {
      uVar13 = 1;
      uVar14 = (**(code **)(*(int *)(*(int *)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x48) + 0x24) +
                                    0x2a4) + 0x10))(1);
      FUN_00735fc4(0x80,*puVar5,0xffffffff,uVar14,uVar13);
      puVar5 = puVar5 + 1;
      piVar1 = (int *)(unaff_EBP + 0x14);
      *piVar1 = *piVar1 + -1;
    } while (*piVar1 != 0);
    FUN_00731e96(0x400,*(undefined4 *)(iVar4 + 0x7c),2);
    cVar3 = func_0x00735f9d(0x800,*(int *)(iVar4 + 0xa8),0,0xff);
    if ((cVar3 != '\0') && (*(int *)(iVar4 + 0xa8) != 0)) {
      FUN_00593e4e(*(undefined4 *)(iVar4 + 0xac),0xc);
    }
    func_0x00735f9d(0x2000,*(undefined4 *)(iVar4 + 0xb4),0,0xf);
    if (*(char *)(iVar9 + 0x20) == '\0') {
      if (*(int *)(iVar9 + 0x38) == 1) {
        iVar9 = *(int *)(iVar9 + 0x10);
      }
      else {
        iVar9 = *(int *)(iVar9 + 0x14);
      }
      iVar9 = iVar9 - *(int *)(*(int *)(unaff_EBP + -0x14) + 0x34);
LAB_00732ef6:
      _DAT_011d3a14 = _DAT_011d3a14 + iVar9;
      return 1;
    }
  }
  *(undefined4 *)(iVar9 + 0x24) = 0;
  *(undefined1 *)(iVar9 + 0x20) = 0;
  return 0;
}


