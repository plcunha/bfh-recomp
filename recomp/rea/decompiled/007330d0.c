// 007330d0 FUN_007330d0 [[007330d0, 00733cfa]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_007330d0(void)

{
  undefined1 uVar1;
  undefined1 *puVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined4 uVar7;
  undefined4 *puVar8;
  int *piVar9;
  undefined1 *puVar10;
  undefined4 *puVar11;
  int *extraout_ECX;
  int unaff_EBP;
  float10 fVar12;
  
  FUN_008adf27(0x4c);
  *(undefined1 *)(unaff_EBP + -0xd) = 0;
  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e18d90);
  iVar6 = *_DAT_011df15c;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  puVar2 = (undefined1 *)(**(code **)(iVar6 + 0x50))(unaff_EBP + -0x58,unaff_EBP + -0xd);
  uVar1 = *puVar2;
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  *(undefined1 *)(extraout_ECX + 0x1c) = uVar1;
  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  *(int *)(unaff_EBP + -0x14) = extraout_ECX[0x12];
  extraout_ECX[0xe] = extraout_ECX[0xb];
  uVar3 = extraout_ECX[0xb] + 1U & 3;
  extraout_ECX[0xb] = uVar3;
  extraout_ECX[0xf] = uVar3;
  if ((char)extraout_ECX[0x1c] == '\0') {
    iVar4 = func_0x0073201a(uVar3);
    iVar5 = FUN_00731ffb(extraout_ECX[0xe]);
    piVar9 = (int *)extraout_ECX[0x12];
    iVar6 = piVar9[0xd];
    *(undefined4 *)(unaff_EBP + -0x3c) = *(undefined4 *)(unaff_EBP + 8);
    *(int *)(unaff_EBP + -0x38) = iVar4;
    *(int *)(unaff_EBP + -0x34) = iVar5;
    if (iVar6 == 0) {
      iVar6 = (**(code **)(*piVar9 + 0x78))();
      uVar7 = FUN_00735c91(1,iVar5 + 8,iVar6 + 0x30);
      FUN_004128d2(uVar7);
      piVar9 = *(int **)(extraout_ECX[0x12] + 0x4c);
      *(int **)(unaff_EBP + -0x20) = piVar9;
      if (piVar9 != (int *)0x0) {
        uVar7 = (**(code **)(*piVar9 + 0x58))();
        uVar7 = FUN_00735c91(0x100,iVar5 + 0x14,uVar7);
        FUN_004128d2(uVar7);
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x20) + 0x74))();
        uVar7 = FUN_00735c91(0x200,iVar5 + 0x20,uVar7);
        FUN_004128d2(uVar7);
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x20) + 0x88))();
        uVar7 = FUN_00735c91(0x400,iVar5 + 0x2c,uVar7);
        FUN_004128d2(uVar7);
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x20) + 0xc4))();
        uVar7 = FUN_00735c91(0x80000,iVar5 + 0x38,uVar7);
        FUN_004128d2(uVar7);
      }
      puVar8 = (undefined4 *)func_0x00735cc3(0x800,iVar5 + 0x68,*(int *)(unaff_EBP + -0x14) + 0x2a4)
      ;
      iVar6 = *(int *)(unaff_EBP + -0x14);
      *(undefined4 *)(iVar4 + 0x68) = *puVar8;
      puVar8 = (undefined4 *)func_0x00735cc3(0x1000,iVar5 + 0x6c,iVar6 + 0x2a0);
      *(undefined4 *)(iVar4 + 0x6c) = *puVar8;
      if (*(int *)(extraout_ECX[0x12] + 0x50) != 0) {
        *(undefined1 *)(iVar4 + 0xb0) = *(undefined1 *)(*(int *)(extraout_ECX[0x12] + 0x50) + 0xf9);
      }
    }
    piVar9 = (int *)(**(code **)(*(int *)extraout_ECX[0x12] + 0xc))(_DAT_00e9982c);
    *(int **)(unaff_EBP + -0x28) = piVar9;
    if (piVar9 != (int *)0x0) {
      fVar12 = (float10)(**(code **)(*piVar9 + 0x128))();
      *(float *)(unaff_EBP + -0x20) = (float)fVar12;
      puVar8 = (undefined4 *)func_0x00735cc3(0x8000,iVar5 + 0x84,unaff_EBP + -0x20);
      piVar9 = *(int **)(unaff_EBP + -0x28);
      *(undefined4 *)(iVar4 + 0x84) = *puVar8;
      uVar1 = (**(code **)(*piVar9 + 0x120))();
      *(undefined1 *)(unaff_EBP + -0xd) = uVar1;
      puVar2 = (undefined1 *)func_0x00735d1c(0x8000,iVar5 + 0x88,unaff_EBP + -0xd);
      *(undefined1 *)(iVar4 + 0x88) = *puVar2;
    }
    puVar8 = (undefined4 *)func_0x00735cc3(2,iVar5 + 0x44,*(int *)(unaff_EBP + -0x14) + 0x29c);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x44) = *puVar8;
    puVar8 = (undefined4 *)func_0x00735cc3(4,iVar5 + 0x48,iVar6 + 0x2b8);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x48) = *puVar8;
    puVar8 = (undefined4 *)func_0x00735cc3(8,iVar5 + 0x4c,iVar6 + 0x2c0);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x4c) = *puVar8;
    puVar8 = (undefined4 *)func_0x00735cc3(0x10,iVar5 + 0x50,iVar6 + 0x2b0);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x50) = *puVar8;
    *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(iVar6 + 0x2a8);
    puVar8 = (undefined4 *)func_0x00735cf4(0x20,iVar5 + 0x54,unaff_EBP + -0x20);
    *(undefined4 *)(iVar4 + 0x54) = *puVar8;
    *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(*(int *)(unaff_EBP + -0x14) + 0x2ac);
    puVar8 = (undefined4 *)func_0x00735cf4(0x20,iVar5 + 0x58,unaff_EBP + -0x20);
    uVar7 = *puVar8;
    *(undefined4 *)(unaff_EBP + -0x1c) = 0;
    *(undefined4 *)(iVar4 + 0x58) = uVar7;
    *(int *)(unaff_EBP + -0x18) = iVar4 + 0x9c;
    do {
      (**(code **)(**(int **)(unaff_EBP + -0x28) + 0x7c))(*(undefined4 *)(unaff_EBP + -0x1c));
      piVar9 = (int *)FUN_0050e7ad();
      *(int **)(unaff_EBP + -0x20) = piVar9;
      if (piVar9 == (int *)0x0) {
        puVar8 = *(undefined4 **)(unaff_EBP + -0x18);
        puVar8[-3] = 0;
        *puVar8 = 0;
      }
      else {
        uVar7 = (**(code **)(*piVar9 + 0x150))();
        *(undefined4 *)(*(int *)(unaff_EBP + -0x18) + -0xc) = uVar7;
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x20) + 0x1b4))();
        **(undefined4 **)(unaff_EBP + -0x18) = uVar7;
      }
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + 1;
      *(int *)(unaff_EBP + -0x18) = *(int *)(unaff_EBP + -0x18) + 4;
    } while (*(int *)(unaff_EBP + -0x1c) < 3);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined1 *)(iVar4 + 0x89) = *(undefined1 *)(iVar6 + 0x378);
    *(undefined1 *)(iVar4 + 0x8a) = *(undefined1 *)(iVar6 + 0x35c);
    *(int *)(unaff_EBP + -0x18) = iVar5;
    *(int *)(unaff_EBP + -0x18) = *(int *)(unaff_EBP + -0x18) - iVar4;
    *(int *)(unaff_EBP + -0x1c) = iVar4 + 0x8b;
    *(int *)(unaff_EBP + -0x20) = iVar6 + 0x439;
    *(undefined4 *)(unaff_EBP + -0x28) = 3;
    do {
      puVar10 = (undefined1 *)
                func_0x00735d1c(0x2000,*(int *)(unaff_EBP + -0x18) + *(int *)(unaff_EBP + -0x1c),
                                *(undefined4 *)(unaff_EBP + -0x20));
      puVar2 = *(undefined1 **)(unaff_EBP + -0x1c);
      *(int *)(unaff_EBP + -0x20) = *(int *)(unaff_EBP + -0x20) + 1;
      uVar1 = *puVar10;
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + 1;
      piVar9 = (int *)(unaff_EBP + -0x28);
      *piVar9 = *piVar9 + -1;
      iVar6 = *piVar9;
      *puVar2 = uVar1;
    } while (iVar6 != 0);
    piVar9 = *(int **)(extraout_ECX[0x12] + 0x44);
    *(int **)(unaff_EBP + -0x20) = piVar9;
    if (piVar9 == (int *)0x0) {
      *(undefined4 *)(iVar4 + 0x5c) = 0;
      *(undefined4 *)(iVar4 + 100) = 0;
    }
    else {
      fVar12 = (float10)(**(code **)(*piVar9 + 0x40))();
      fVar12 = (float10)FUN_004873c3(0,(float)fVar12);
      fVar12 = (float10)FUN_00497519((float)fVar12);
      *(double *)(unaff_EBP + -0x2c) = (double)fVar12;
      (**(code **)(**(int **)(unaff_EBP + -0x20) + 0xa8))();
      uVar7 = FUN_008ae610();
      *(undefined4 *)(unaff_EBP + -0x28) = uVar7;
      puVar8 = (undefined4 *)func_0x00735cf4(0x40,iVar5 + 0x5c,unaff_EBP + -0x28);
      piVar9 = *(int **)(unaff_EBP + -0x20);
      *(undefined4 *)(iVar4 + 0x5c) = *puVar8;
      uVar7 = (**(code **)(*piVar9 + 0x140))();
      piVar9 = *(int **)(unaff_EBP + -0x20);
      *(undefined4 *)(iVar4 + 100) = uVar7;
      uVar7 = (**(code **)(*piVar9 + 0x174))();
      *(undefined4 *)(unaff_EBP + -0x28) = uVar7;
      puVar8 = (undefined4 *)func_0x00735cf4(0x80,iVar5 + 0x60,unaff_EBP + -0x28);
      *(undefined4 *)(iVar4 + 0x60) = *puVar8;
    }
    iVar6 = iVar4 + 0x70;
    *(undefined4 *)(unaff_EBP + -0x20) = 0x1dc;
    *(int *)(unaff_EBP + -0x20) = *(int *)(unaff_EBP + -0x20) - iVar4;
    *(int *)(unaff_EBP + -0x1c) = iVar6;
    *(undefined4 *)(unaff_EBP + -0x28) = 3;
    while( true ) {
      puVar11 = (undefined4 *)
                func_0x00735d44(0x2000,iVar6 + *(int *)(unaff_EBP + -0x18),
                                *(int *)(unaff_EBP + -0x20) + iVar6 + extraout_ECX[0x12]);
      puVar8 = *(undefined4 **)(unaff_EBP + -0x1c);
      uVar7 = *puVar11;
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + 4;
      piVar9 = (int *)(unaff_EBP + -0x28);
      *piVar9 = *piVar9 + -1;
      iVar6 = *piVar9;
      *puVar8 = uVar7;
      if (iVar6 == 0) break;
      iVar6 = *(int *)(unaff_EBP + -0x1c);
    }
    puVar8 = (undefined4 *)func_0x00735cf4(0x4000,iVar5 + 0x7c,extraout_ECX[0x12] + 0x2c4);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x7c) = *puVar8;
    uVar7 = (**(code **)(*(int *)(iVar6 + 0x19c) + 0x8c))();
    *(undefined4 *)(unaff_EBP + -0x28) = uVar7;
    puVar8 = (undefined4 *)func_0x00735cf4(0x20000,iVar5 + 0xa8,unaff_EBP + -0x28);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0xa8) = *puVar8;
    iVar6 = (**(code **)(*(int *)(iVar6 + 0x19c) + 0x8c))();
    if (iVar6 != 0) {
      iVar6 = *(int *)(unaff_EBP + -0x14) + 0x19c;
      FUN_004f5213(iVar6);
      fVar12 = (float10)FUN_006c71a7(iVar6);
      *(float *)(unaff_EBP + -0x28) = (float)fVar12;
      puVar8 = (undefined4 *)func_0x00735cc3(0x20000,iVar5 + 0xac,unaff_EBP + -0x28);
      iVar6 = *(int *)(unaff_EBP + -0x14);
      *(undefined4 *)(iVar4 + 0xac) = *puVar8;
      iVar6 = (**(code **)(*(int *)(iVar6 + 0x194) + 0x10))();
      if (iVar6 != 0) {
        piVar9 = (int *)(**(code **)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x194) + 0x10))();
        iVar6 = (**(code **)(*piVar9 + 0x1e8))(0);
        if (iVar6 != 0) {
          piVar9 = (int *)(**(code **)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x194) + 0x10))();
          piVar9 = (int *)(**(code **)(*piVar9 + 0x1e8))(0);
          piVar9 = (int *)(**(code **)(*piVar9 + 0xc))(_DAT_00e9958c);
          (**(code **)(*piVar9 + 0xe4))();
          FUN_004ebdce();
          puVar8 = (undefined4 *)func_0x00735cc3(8,iVar5 + 0x4c,unaff_EBP + -0x30);
          *(undefined4 *)(iVar4 + 0x4c) = *puVar8;
        }
      }
    }
    fVar12 = (float10)(**(code **)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x19c) + 0xa4))();
    *(float *)(iVar4 + 0x80) = (float)fVar12;
    if (*(char *)(*(int *)(unaff_EBP + -0x14) + 0x438) != '\0') {
      uVar3 = (**(code **)(*extraout_ECX + 0x24))();
      **(uint **)(unaff_EBP + 8) = **(uint **)(unaff_EBP + 8) | uVar3;
      *(undefined1 *)(*(int *)(unaff_EBP + -0x14) + 0x438) = 0;
    }
    piVar9 = (int *)(*(int *)(unaff_EBP + -0x14) + 0x194);
    iVar6 = *piVar9;
    *(int **)(unaff_EBP + -0x28) = piVar9;
    uVar7 = (**(code **)(iVar6 + 0x178))();
    *(undefined4 *)(unaff_EBP + 8) = uVar7;
    puVar8 = (undefined4 *)func_0x00735cf4(0x100000,iVar5 + 0xb4,unaff_EBP + 8);
    *(undefined4 *)(iVar4 + 0xb4) = *puVar8;
    piVar9 = *(int **)(extraout_ECX[0x12] + 0x94);
    if (piVar9 == (int *)0x0) {
      uVar7 = 0x3f800000;
    }
    else {
      (**(code **)(*piVar9 + 0x44))(1);
      fVar12 = (float10)(**(code **)(*piVar9 + 0x70))();
      *(float *)(unaff_EBP + 8) = (float)fVar12;
      puVar8 = (undefined4 *)func_0x00735cc3(0x200000,iVar5 + 0xb8,unaff_EBP + 8);
      uVar7 = *puVar8;
    }
    piVar9 = *(int **)(unaff_EBP + -0x28);
    *(undefined4 *)(iVar4 + 0xb8) = uVar7;
    uVar1 = (**(code **)(*piVar9 + 0x150))();
    *(undefined1 *)(unaff_EBP + -0xe) = uVar1;
    iVar6 = unaff_EBP + -0xe;
    uVar7 = 0x400000;
  }
  else {
    iVar4 = func_0x0073201a(uVar3);
    iVar5 = FUN_00731ffb(extraout_ECX[0xe]);
    piVar9 = (int *)extraout_ECX[0x12];
    iVar6 = piVar9[0xd];
    *(undefined4 *)(unaff_EBP + -0x3c) = *(undefined4 *)(unaff_EBP + 8);
    *(int *)(unaff_EBP + -0x38) = iVar4;
    *(int *)(unaff_EBP + -0x34) = iVar5;
    if (iVar6 == 0) {
      iVar6 = (**(code **)(*piVar9 + 0x78))();
      uVar7 = FUN_00735c91(1,iVar5 + 8,iVar6 + 0x30);
      FUN_004128d2(uVar7);
      piVar9 = *(int **)(extraout_ECX[0x12] + 0x4c);
      *(int **)(unaff_EBP + -0x1c) = piVar9;
      if (piVar9 != (int *)0x0) {
        uVar7 = (**(code **)(*piVar9 + 0x58))();
        uVar7 = FUN_00735c91(0x10000,iVar5 + 0x14,uVar7);
        FUN_004128d2(uVar7);
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x1c) + 0x74))();
        uVar7 = FUN_00735c91(0x20000,iVar5 + 0x20,uVar7);
        FUN_004128d2(uVar7);
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x1c) + 0x88))();
        uVar7 = FUN_00735c91(0x40000,iVar5 + 0x2c,uVar7);
        FUN_004128d2(uVar7);
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x1c) + 0xc4))();
        uVar7 = FUN_00735c91(0x80000,iVar5 + 0x38,uVar7);
        FUN_004128d2(uVar7);
      }
      puVar8 = (undefined4 *)func_0x00735cc3(0x20,iVar5 + 0x68,*(int *)(unaff_EBP + -0x14) + 0x2a4);
      iVar6 = *(int *)(unaff_EBP + -0x14);
      *(undefined4 *)(iVar4 + 0x68) = *puVar8;
      puVar8 = (undefined4 *)func_0x00735cc3(0x40,iVar5 + 0x6c,iVar6 + 0x2a0);
      *(undefined4 *)(iVar4 + 0x6c) = *puVar8;
      if (*(int *)(extraout_ECX[0x12] + 0x50) != 0) {
        *(undefined1 *)(iVar4 + 0xb0) = *(undefined1 *)(*(int *)(extraout_ECX[0x12] + 0x50) + 0xf9);
      }
    }
    uVar7 = (**(code **)(*(int *)extraout_ECX[0x12] + 0xc))(_DAT_00e9982c);
    *(undefined4 *)(unaff_EBP + -0x20) = uVar7;
    puVar8 = (undefined4 *)func_0x00735cc3(2,iVar5 + 0x44,*(int *)(unaff_EBP + -0x14) + 0x29c);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x44) = *puVar8;
    puVar8 = (undefined4 *)func_0x00735cc3(4,iVar5 + 0x48,iVar6 + 0x2b8);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x48) = *puVar8;
    puVar8 = (undefined4 *)func_0x00735cc3(8,iVar5 + 0x4c,iVar6 + 0x2c0);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x4c) = *puVar8;
    puVar8 = (undefined4 *)func_0x00735cc3(0x10,iVar5 + 0x50,iVar6 + 0x2b0);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x50) = *puVar8;
    *(undefined4 *)(unaff_EBP + -0x28) = *(undefined4 *)(iVar6 + 0x2a8);
    puVar8 = (undefined4 *)func_0x00735cf4(0x200,iVar5 + 0x54,unaff_EBP + -0x28);
    *(undefined4 *)(iVar4 + 0x54) = *puVar8;
    *(undefined4 *)(unaff_EBP + -0x28) = *(undefined4 *)(*(int *)(unaff_EBP + -0x14) + 0x2ac);
    puVar8 = (undefined4 *)func_0x00735cf4(0x200,iVar5 + 0x58,unaff_EBP + -0x28);
    uVar7 = *puVar8;
    *(undefined4 *)(unaff_EBP + -0x1c) = 0;
    *(undefined4 *)(iVar4 + 0x58) = uVar7;
    *(int *)(unaff_EBP + -0x18) = iVar4 + 0x9c;
    do {
      (**(code **)(**(int **)(unaff_EBP + -0x20) + 0x7c))(*(undefined4 *)(unaff_EBP + -0x1c));
      piVar9 = (int *)FUN_0050e7ad();
      *(int **)(unaff_EBP + -0x28) = piVar9;
      if (piVar9 == (int *)0x0) {
        puVar8 = *(undefined4 **)(unaff_EBP + -0x18);
        puVar8[-3] = 0;
        *puVar8 = 0;
      }
      else {
        uVar7 = (**(code **)(*piVar9 + 0x150))();
        *(undefined4 *)(*(int *)(unaff_EBP + -0x18) + -0xc) = uVar7;
        uVar7 = (**(code **)(**(int **)(unaff_EBP + -0x28) + 0x1b4))();
        **(undefined4 **)(unaff_EBP + -0x18) = uVar7;
      }
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + 1;
      *(int *)(unaff_EBP + -0x18) = *(int *)(unaff_EBP + -0x18) + 4;
    } while (*(int *)(unaff_EBP + -0x1c) < 3);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined1 *)(iVar4 + 0x89) = *(undefined1 *)(iVar6 + 0x378);
    *(undefined1 *)(iVar4 + 0x8a) = *(undefined1 *)(iVar6 + 0x35c);
    *(int *)(unaff_EBP + -0x18) = iVar5;
    *(int *)(unaff_EBP + -0x18) = *(int *)(unaff_EBP + -0x18) - iVar4;
    *(int *)(unaff_EBP + -0x1c) = iVar4 + 0x8b;
    *(int *)(unaff_EBP + -0x20) = iVar6 + 0x439;
    *(undefined4 *)(unaff_EBP + -0x28) = 3;
    do {
      puVar10 = (undefined1 *)
                func_0x00735d1c(0x80,*(int *)(unaff_EBP + -0x18) + *(int *)(unaff_EBP + -0x1c),
                                *(undefined4 *)(unaff_EBP + -0x20));
      puVar2 = *(undefined1 **)(unaff_EBP + -0x1c);
      *(int *)(unaff_EBP + -0x20) = *(int *)(unaff_EBP + -0x20) + 1;
      uVar1 = *puVar10;
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + 1;
      piVar9 = (int *)(unaff_EBP + -0x28);
      *piVar9 = *piVar9 + -1;
      iVar6 = *piVar9;
      *puVar2 = uVar1;
    } while (iVar6 != 0);
    piVar9 = *(int **)(extraout_ECX[0x12] + 0x44);
    *(int **)(unaff_EBP + -0x28) = piVar9;
    if (piVar9 == (int *)0x0) {
      *(undefined4 *)(iVar4 + 0x5c) = 0;
      *(undefined4 *)(iVar4 + 100) = 0;
    }
    else {
      fVar12 = (float10)(**(code **)(*piVar9 + 0x40))();
      fVar12 = (float10)FUN_004873c3(0,(float)fVar12);
      fVar12 = (float10)FUN_00497519((float)fVar12);
      *(double *)(unaff_EBP + -0x24) = (double)fVar12;
      (**(code **)(**(int **)(unaff_EBP + -0x28) + 0xa8))();
      uVar7 = FUN_008ae610();
      *(undefined4 *)(unaff_EBP + -0x20) = uVar7;
      puVar8 = (undefined4 *)func_0x00735cf4(0x100,iVar5 + 0x5c,unaff_EBP + -0x20);
      piVar9 = *(int **)(unaff_EBP + -0x28);
      *(undefined4 *)(iVar4 + 0x5c) = *puVar8;
      uVar7 = (**(code **)(*piVar9 + 0x140))();
      *(undefined4 *)(iVar4 + 100) = uVar7;
    }
    iVar6 = iVar4 + 0x70;
    *(undefined4 *)(unaff_EBP + -0x20) = 0x1dc;
    *(int *)(unaff_EBP + -0x20) = *(int *)(unaff_EBP + -0x20) - iVar4;
    *(int *)(unaff_EBP + -0x1c) = iVar6;
    *(undefined4 *)(unaff_EBP + -0x28) = 3;
    while( true ) {
      puVar11 = (undefined4 *)
                func_0x00735d44(0x80,iVar6 + *(int *)(unaff_EBP + -0x18),
                                extraout_ECX[0x12] + *(int *)(unaff_EBP + -0x20) + iVar6);
      puVar8 = *(undefined4 **)(unaff_EBP + -0x1c);
      uVar7 = *puVar11;
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + 4;
      piVar9 = (int *)(unaff_EBP + -0x28);
      *piVar9 = *piVar9 + -1;
      iVar6 = *piVar9;
      *puVar8 = uVar7;
      if (iVar6 == 0) break;
      iVar6 = *(int *)(unaff_EBP + -0x1c);
    }
    puVar8 = (undefined4 *)func_0x00735cf4(0x400,iVar5 + 0x7c,extraout_ECX[0x12] + 0x2c4);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0x7c) = *puVar8;
    uVar7 = (**(code **)(*(int *)(iVar6 + 0x19c) + 0x8c))();
    *(undefined4 *)(unaff_EBP + -0x28) = uVar7;
    puVar8 = (undefined4 *)func_0x00735cf4(0x800,iVar5 + 0xa8,unaff_EBP + -0x28);
    iVar6 = *(int *)(unaff_EBP + -0x14);
    *(undefined4 *)(iVar4 + 0xa8) = *puVar8;
    iVar6 = (**(code **)(*(int *)(iVar6 + 0x19c) + 0x8c))();
    if (iVar6 != 0) {
      iVar6 = *(int *)(unaff_EBP + -0x14) + 0x19c;
      FUN_004f5213(iVar6);
      fVar12 = (float10)FUN_006c71a7(iVar6);
      *(float *)(unaff_EBP + -0x28) = (float)fVar12;
      puVar8 = (undefined4 *)func_0x00735cc3(0x800,iVar5 + 0xac,unaff_EBP + -0x28);
      iVar6 = *(int *)(unaff_EBP + -0x14);
      *(undefined4 *)(iVar4 + 0xac) = *puVar8;
      iVar6 = (**(code **)(*(int *)(iVar6 + 0x194) + 0x10))();
      if (iVar6 != 0) {
        piVar9 = (int *)(**(code **)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x194) + 0x10))();
        iVar6 = (**(code **)(*piVar9 + 0x1e8))(0);
        if (iVar6 != 0) {
          piVar9 = (int *)(**(code **)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x194) + 0x10))();
          piVar9 = (int *)(**(code **)(*piVar9 + 0x1e8))(0);
          piVar9 = (int *)(**(code **)(*piVar9 + 0xc))(_DAT_00e9958c);
          (**(code **)(*piVar9 + 0xe4))();
          FUN_004ebdce();
          puVar8 = (undefined4 *)func_0x00735cc3(8,iVar5 + 0x4c,unaff_EBP + -0x30);
          *(undefined4 *)(iVar4 + 0x4c) = *puVar8;
        }
      }
    }
    fVar12 = (float10)(**(code **)(*(int *)(*(int *)(unaff_EBP + -0x14) + 0x19c) + 0xa4))();
    *(float *)(iVar4 + 0x80) = (float)fVar12;
    if (*(char *)(*(int *)(unaff_EBP + -0x14) + 0x438) != '\0') {
      uVar3 = (**(code **)(*extraout_ECX + 0x24))();
      **(uint **)(unaff_EBP + 8) = **(uint **)(unaff_EBP + 8) | uVar3;
      *(undefined1 *)(*(int *)(unaff_EBP + -0x14) + 0x438) = 0;
    }
    piVar9 = (int *)(*(int *)(unaff_EBP + -0x14) + 0x194);
    iVar6 = *piVar9;
    *(int **)(unaff_EBP + -0x28) = piVar9;
    uVar7 = (**(code **)(iVar6 + 0x178))();
    *(undefined4 *)(unaff_EBP + 8) = uVar7;
    puVar8 = (undefined4 *)func_0x00735cf4(0x2000,iVar5 + 0xb4,unaff_EBP + 8);
    *(undefined4 *)(iVar4 + 0xb4) = *puVar8;
    piVar9 = *(int **)(extraout_ECX[0x12] + 0x94);
    if (piVar9 == (int *)0x0) {
      uVar7 = 0x3f800000;
    }
    else {
      (**(code **)(*piVar9 + 0x44))(1);
      fVar12 = (float10)(**(code **)(*piVar9 + 0x70))();
      *(float *)(unaff_EBP + 8) = (float)fVar12;
      puVar8 = (undefined4 *)func_0x00735cc3(0x4000,iVar5 + 0xb8,unaff_EBP + 8);
      uVar7 = *puVar8;
    }
    piVar9 = *(int **)(unaff_EBP + -0x28);
    *(undefined4 *)(iVar4 + 0xb8) = uVar7;
    uVar1 = (**(code **)(*piVar9 + 0x150))();
    *(undefined1 *)(unaff_EBP + 0xb) = uVar1;
    iVar6 = unaff_EBP + 0xb;
    uVar7 = 0x8000;
  }
  puVar2 = (undefined1 *)func_0x00735d1c(uVar7,iVar5 + 0xbc,iVar6);
  *(undefined1 *)(iVar4 + 0xbc) = *puVar2;
  return;
}


