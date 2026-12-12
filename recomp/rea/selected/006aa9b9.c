// 006aa9b9 FUN_006aa9b9 [[006aa9b9, 006aab91] [006aab98, 006abad9]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006aa9b9(void)

{
  float *pfVar1;
  float fVar2;
  float fVar3;
  float fVar4;
  undefined *puVar5;
  char cVar6;
  int iVar7;
  uint uVar8;
  int *piVar9;
  int *piVar10;
  int *extraout_ECX;
  int iVar11;
  uint extraout_ECX_00;
  uint *unaff_EBP;
  uint *puVar12;
  uint *puVar13;
  float10 fVar14;
  uint auStack_194 [64];
  undefined4 uStack_94;
  undefined4 uStack_90;
  uint *puStack_8c;
  uint *puStack_88;
  uint *puStack_84;
  uint *puStack_80;
  uint *puStack_7c;
  char *pcStack_78;
  char *pcStack_74;
  undefined4 uStack_70;
  undefined4 uStack_6c;
  
  uStack_6c = 0x22c;
  uStack_70 = 0x6aa9cc;
  FUN_008adf27();
  piVar9 = (int *)unaff_EBP[0x1c];
  unaff_EBP[0x11] = 0;
  if (piVar9 == (int *)0x0) goto LAB_006abac5;
  uStack_70 = 0x6aa9e8;
  cVar6 = (**(code **)(*piVar9 + 0x484))();
  if (cVar6 == '\0') {
    uStack_70 = DAT_00e9958c;
    pcStack_74 = (char *)0x6aa9f9;
    iVar7 = (**(code **)(*extraout_ECX + 0xc))();
    if (*(int **)(iVar7 + 0x94) != (int *)0x0) {
      uStack_70 = 1;
      pcStack_74 = (char *)0x6aaa0a;
      (**(code **)(**(int **)(iVar7 + 0x94) + 0x54))();
    }
  }
  uStack_70 = 1;
  pcStack_74 = (char *)0x6aaa16;
  (**(code **)(*piVar9 + 0x480))();
  iVar7 = _DAT_00d2b170;
  *unaff_EBP = unaff_EBP[0x1f] & 4;
  if ((unaff_EBP[0x1f] & 4) == 0) {
    if (0.0 < (float)extraout_ECX[200]) {
      unaff_EBP[0x19] = (uint)((float)extraout_ECX[200] - (float)unaff_EBP[0x1e]);
      extraout_ECX[200] = unaff_EBP[0x19];
      if ((float)unaff_EBP[0x19] <= 0.0) {
        extraout_ECX[200] = iVar7;
      }
    }
    if (0.0 < (float)extraout_ECX[0xc9]) {
      unaff_EBP[0x19] = (uint)((float)extraout_ECX[0xc9] - (float)unaff_EBP[0x1e]);
      extraout_ECX[0xc9] = unaff_EBP[0x19];
      if ((float)unaff_EBP[0x19] <= 0.0) {
        extraout_ECX[0xc9] = iVar7;
      }
    }
  }
  pfVar1 = (float *)(extraout_ECX + 0x111);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - (float)unaff_EBP[0x1e];
    goto LAB_006abac5;
  }
  extraout_ECX[0xaf] = 0;
  extraout_ECX[0xad] = 0;
  *(bool *)((int)unaff_EBP + 0x5f) = extraout_ECX[0xd] != 0;
  if (*(char *)((int)unaff_EBP + 0x5f) != '\0') {
    pcStack_74 = (char *)0x6aaada;
    cVar6 = FUN_006a5f62();
    if (cVar6 == '\0') goto LAB_006abac5;
  }
  piVar9 = *(int **)(*(int *)extraout_ECX[0x8f] + 0x10);
  if (piVar9 == (int *)0x0) {
    pcStack_74 = "camera";
    pcStack_78 = (char *)0x6aaaff;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    pcStack_78 = 
    "c:\\monkey\\bfh_main.heroes.game\\Projects\\bfh\\BFH_MainBranch\\Code\\BF2\\Game\\Objects\\Game\\Soldier.cpp"
    ;
    unaff_EBP[-1] = 0;
    puStack_7c = (uint *)0x6aab10;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_7c = unaff_EBP + -10;
    puStack_80 = (uint *)0x3b5;
    puStack_84 = unaff_EBP + -0x11;
    puStack_88 = (uint *)0x5;
    *(undefined1 *)(unaff_EBP + -1) = 1;
    puStack_8c = (uint *)0x6aab2e;
    iVar7 = FUN_00864e67();
    puStack_80 = (uint *)(iVar7 + 0x40);
    puStack_7c = (uint *)0xdec5e4;
    *(undefined1 *)(unaff_EBP + -1) = 2;
    puStack_84 = (uint *)0x6aab40;
    thunk_FUN_00402f3a();
    *(undefined1 *)(unaff_EBP + -1) = 1;
    puStack_7c = (uint *)0x6aab51;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -1) = 0;
    puStack_7c = (uint *)0x6aab5e;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    unaff_EBP[-1] = 0xffffffff;
    puStack_7c = (uint *)0x6aab6b;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  pcStack_74 = (char *)DAT_00e9958c;
  pcStack_78 = (char *)0x6aab78;
  (**(code **)(*piVar9 + 0xc))();
  iVar7 = extraout_ECX[0x11];
  puVar12 = (uint *)unaff_EBP[0x1d];
  puVar13 = unaff_EBP + -0x8e;
  for (iVar11 = 0x46; iVar11 != 0; iVar11 = iVar11 + -1) {
    *puVar13 = *puVar12;
    puVar12 = puVar12 + 1;
    puVar13 = puVar13 + 1;
  }
  if (iVar7 == 0) {
    pcStack_78 = "getArmorGLComp()";
    puStack_7c = (uint *)0x6aaba6;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_7c = (uint *)0xdec698;
    unaff_EBP[-1] = 3;
    puStack_80 = (uint *)0x6aabbb;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    puStack_80 = unaff_EBP + -0x11;
    puStack_84 = (uint *)0x3ba;
    puStack_88 = unaff_EBP + -10;
    puStack_8c = (uint *)0x5;
    *(undefined1 *)(unaff_EBP + -1) = 4;
    uStack_90 = 0x6aabd9;
    iVar11 = FUN_00864e67();
    iVar7 = extraout_ECX[0x65];
    *(undefined1 *)(unaff_EBP + -1) = 5;
    puStack_80 = (uint *)0x6aabec;
    uVar8 = (**(code **)(iVar7 + 0x10))();
    puStack_80 = (uint *)0xdec66c;
    puStack_88 = (uint *)0xdec678;
    puStack_8c = (uint *)(iVar11 + 0x40);
    unaff_EBP[0x19] = uVar8;
    uStack_90 = 0x6aac03;
    thunk_FUN_00402f3a();
    puStack_88 = (uint *)0x6aac0d;
    puStack_88 = (uint *)__6__basic_ostream_DU__char_traits_D_std___std__QAEAAV01_PBX_Z();
    puStack_8c = (uint *)0x6aac13;
    thunk_FUN_00402f3a();
    puStack_84 = (uint *)0x6aac21;
    piVar9 = (int *)FUN_0092b01e();
    uVar8 = *(int *)(*piVar9 + 4) + (int)piVar9;
    if ((uVar8 & ~-(uint)((*(uint *)(uVar8 + 8) & 6) != 0)) == 0) {
      puStack_84 = (uint *)&DAT_00dec6fc;
      puStack_88 = (uint *)0x6aac58;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      unaff_EBP[0x11] = 1;
    }
    else {
      puStack_84 = (uint *)0x6aac41;
      piVar9 = (int *)(**(code **)(extraout_ECX[0x65] + 0x10))();
      puStack_84 = (uint *)0x6aac48;
      (**(code **)(*piVar9 + 0x20))();
    }
    if ((unaff_EBP[0x11] & 1) != 0) {
      puStack_84 = (uint *)0x6aac6e;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    *(undefined1 *)(unaff_EBP + -1) = 4;
    puStack_84 = (uint *)0x6aac7d;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -1) = 3;
    puStack_84 = (uint *)0x6aac8a;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    unaff_EBP[-1] = 0xffffffff;
    puStack_84 = (uint *)0x6aac97;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  if ((int *)extraout_ECX[0x11] != (int *)0x0) {
    pcStack_78 = (char *)0x6aaca7;
    iVar7 = (**(code **)(*(int *)extraout_ECX[0x11] + 0x7c))();
    if (iVar7 != 1) {
      piVar9 = *(int **)extraout_ECX[0x97];
      piVar10 = (int *)unaff_EBP[0x1c];
      if (piVar9 != (int *)extraout_ECX[0x97]) {
        do {
          if (piVar9[2] == 0) {
            pcStack_78 = "*it";
            puStack_7c = (uint *)0x6aacd7;
            __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
            puStack_7c = (uint *)0xdec708;
            unaff_EBP[-1] = 6;
            puStack_80 = (uint *)0x6aacec;
            __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
            puStack_80 = unaff_EBP + -0x11;
            puStack_84 = (uint *)0x3c1;
            puStack_88 = unaff_EBP + -10;
            puStack_8c = (uint *)0x5;
            *(undefined1 *)(unaff_EBP + -1) = 7;
            uStack_90 = 0x6aad0a;
            FUN_00864e67();
            puStack_80 = (uint *)0x6aad15;
            FUN_0086527b();
            *(undefined1 *)(unaff_EBP + -1) = 6;
            puStack_80 = (uint *)0x6aad22;
            __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
            unaff_EBP[-1] = 0xffffffff;
            puStack_80 = (uint *)0x6aad2f;
            __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
          }
          pcStack_78 = (char *)unaff_EBP[0x1f];
          puStack_7c = (uint *)unaff_EBP[0x1e];
          puStack_80 = (uint *)unaff_EBP[0x1d];
          puStack_88 = (uint *)0x6aad48;
          puStack_84 = (uint *)piVar10;
          (**(code **)(*(int *)piVar9[2] + 0xfc))();
          piVar9 = (int *)*piVar9;
        } while (piVar9 != (int *)extraout_ECX[0x97]);
      }
      pcStack_78 = (char *)0x6aad5d;
      uVar8 = (**(code **)(*piVar10 + 0x54))();
      unaff_EBP[0x14] = uVar8;
      pcStack_78 = (char *)0x6aad6a;
      uVar8 = (**(code **)(*piVar10 + 0xc4))();
      if (uVar8 == unaff_EBP[0x14]) {
LAB_006aadac:
        pcStack_78 = (char *)0x0;
        puStack_7c = (uint *)0x6aadbe;
        (**(code **)(extraout_ECX[0x65] + 0x14c))();
      }
      else {
        pcStack_78 = (char *)0x6aad77;
        piVar9 = (int *)FUN_00465d6f();
        if (piVar9 == (int *)0x0) goto LAB_006aadac;
        pcStack_78 = (char *)0x6aad85;
        cVar6 = (**(code **)(*piVar9 + 0x154))();
        if (cVar6 == '\0') goto LAB_006aadac;
        iVar7 = extraout_ECX[0x65];
        pcStack_78 = (char *)0x28;
        puStack_7c = (uint *)0x6aad9e;
        uVar8 = FUN_00501cd9();
        pcStack_78 = (char *)(uVar8 & 0xff);
        puStack_7c = (uint *)0x6aadaa;
        (**(code **)(iVar7 + 0x14c))();
      }
      piVar10 = extraout_ECX + 0x65;
      puStack_7c = (uint *)0x9;
      puStack_80 = (uint *)0x6aadcb;
      fVar14 = (float10)FUN_005182d1();
      unaff_EBP[0xf] = (uint)(float)fVar14;
      unaff_EBP[0x19] = 0;
      puStack_7c = (uint *)_DAT_00d7218c;
      puStack_80 = (uint *)0x6aade5;
      FUN_006ae15d();
      puStack_7c = (uint *)_DAT_00d7218c;
      puStack_80 = (uint *)0x6aadf7;
      FUN_006ae15d();
      puStack_7c = (uint *)0x3f800000;
      puStack_80 = (uint *)_DAT_00d2b170;
      puStack_84 = (uint *)0x3;
      puStack_88 = (uint *)0x6aae15;
      fVar14 = (float10)FUN_005182d1();
      puStack_84 = (uint *)(float)fVar14;
      puStack_88 = (uint *)0x6aae1e;
      fVar14 = (float10)FUN_00406680();
      unaff_EBP[0x1d] = (uint)(float)fVar14;
      *(double *)(unaff_EBP + 0x10) = (double)(float)unaff_EBP[0x1d];
      puStack_7c = (uint *)unaff_EBP[0x1d];
      puStack_80 = (uint *)0x6aae33;
      fVar14 = (float10)FUN_0065b179();
      unaff_EBP[0x1f] =
           (uint)(float)((float10)*(double *)(unaff_EBP + 0x10) *
                        (float10)*(double *)(unaff_EBP + 0x10));
      unaff_EBP[0x1d] = (uint)(float)(fVar14 * (float10)(float)unaff_EBP[0x1f]);
      puStack_7c = (uint *)_DAT_00d7218c;
      puStack_80 = (uint *)0x6aae54;
      FUN_006ae15d();
      piVar9 = (int *)unaff_EBP[0x1c];
      puStack_7c = (uint *)0x6aae61;
      cVar6 = (**(code **)(*piVar9 + 0x570))();
      if (cVar6 != '\0') {
        unaff_EBP[0x1d] = 0;
      }
      if ((char)extraout_ECX[0xf4] != '\0') {
        fVar2 = (float)unaff_EBP[0x1d];
        *(char *)(extraout_ECX + 0xf4) = '\0';
        unaff_EBP[0x1d] = (uint)(fVar2 / (float)_DAT_00d72550);
      }
      puStack_7c = (uint *)0x3f800000;
      puStack_80 = (uint *)_DAT_00d2b170;
      puStack_84 = (uint *)0x0;
      puStack_88 = (uint *)0x6aaea2;
      fVar14 = (float10)FUN_005182d1();
      puStack_84 = (uint *)(float)fVar14;
      puStack_88 = (uint *)0x6aaeab;
      fVar14 = (float10)FUN_00406680();
      unaff_EBP[0x13] = (uint)(float)fVar14;
      *(double *)(unaff_EBP + 0x10) = (double)(float)unaff_EBP[0x13];
      puStack_7c = (uint *)unaff_EBP[0x13];
      puStack_80 = (uint *)0x6aaec0;
      fVar14 = (float10)FUN_0065b179();
      unaff_EBP[0x1f] =
           (uint)(float)((float10)*(double *)(unaff_EBP + 0x10) *
                        (float10)*(double *)(unaff_EBP + 0x10));
      unaff_EBP[0x13] = (uint)(float)(fVar14 * (float10)(float)unaff_EBP[0x1f]);
      puStack_7c = (uint *)_DAT_00d7218c;
      puStack_80 = (uint *)0x6aaee1;
      FUN_006ae15d();
      puStack_7c = (uint *)0x6aaeeb;
      cVar6 = (**(code **)(*piVar9 + 0x570))();
      if (cVar6 != '\0') {
        unaff_EBP[0x13] = 0;
      }
      puStack_7c = (uint *)0x4;
      puStack_80 = (uint *)0x6aaf01;
      fVar14 = (float10)FUN_005182d1();
      puStack_7c = (uint *)0x5;
      unaff_EBP[0x18] = (uint)(float)(fVar14 * (float10)*(float *)PTR_DAT_0111e3c4);
      puStack_80 = (uint *)0x6aaf18;
      fVar14 = (float10)FUN_005182d1();
      unaff_EBP[0x16] = (uint)(float)(fVar14 * (float10)*(float *)PTR_DAT_0111e3c8);
      puStack_7c = (uint *)_DAT_00d7218c;
      puStack_80 = (uint *)0x6aaf34;
      FUN_006ae15d();
      puStack_7c = (uint *)_DAT_00d7218c;
      puStack_80 = (uint *)0x6aaf46;
      FUN_006ae15d();
      puStack_7c = (uint *)0x6aaf4d;
      iVar7 = (**(code **)(*piVar10 + 0x10))();
      if (iVar7 != 0) {
        puStack_7c = (uint *)0x6aaf58;
        fVar14 = (float10)FUN_006a8934();
        unaff_EBP[0x1f] = (uint)(float)fVar14;
        unaff_EBP[0x18] = (uint)((float)unaff_EBP[0x1f] * (float)unaff_EBP[0x18]);
        unaff_EBP[0x16] = (uint)((float)unaff_EBP[0x1f] * (float)unaff_EBP[0x16]);
      }
      if (0.0 < (float)extraout_ECX[0x114]) {
        unaff_EBP[0xf] = 0;
      }
      if ((char)extraout_ECX[0xd7] != '\0') {
        unaff_EBP[0xf] = 0;
      }
      *(undefined1 *)((int)unaff_EBP + 0x7f) = 0;
      *(undefined1 *)(unaff_EBP + 4) = 0;
      if (((float)unaff_EBP[0xf] != 0.0) &&
         (iVar7 = extraout_ECX[0xaa], *(undefined1 *)((int)unaff_EBP + 0x7f) = 1, iVar7 != 0)) {
        unaff_EBP[0xf] = 0;
      }
      if ((float)unaff_EBP[0x19] != 0.0) {
        *(undefined1 *)(unaff_EBP + 4) = 1;
      }
      if (*(char *)((int)unaff_EBP + 0x5f) != '\0') {
        unaff_EBP[0x13] = 0;
        *(undefined1 *)((int)unaff_EBP + 0x7f) = 0;
        unaff_EBP[0x1d] = 0;
        *(undefined1 *)(unaff_EBP + 4) = 0;
        unaff_EBP[0xf] = 0;
      }
      puStack_7c = (uint *)0x6aafdd;
      fVar14 = (float10)FUN_006a6334();
      unaff_EBP[0x18] = (uint)(float)(fVar14 + (float10)(float)unaff_EBP[0x18]);
      puStack_7c = (uint *)0x6aafea;
      fVar14 = (float10)FUN_006a6376();
      unaff_EBP[0x19] = (uint)(float)fVar14;
      puVar5 = PTR_DAT_0111e37c;
      unaff_EBP[0x16] = (uint)((float)unaff_EBP[0x19] + (float)unaff_EBP[0x16]);
      unaff_EBP[0x12] = unaff_EBP[0x18];
      extraout_ECX[0xd4] = unaff_EBP[0x18];
      extraout_ECX[0xd5] = unaff_EBP[0x16];
      extraout_ECX[0xac] = (int)((float)unaff_EBP[0x16] + (float)extraout_ECX[0xac]);
      unaff_EBP[0x16] = _DAT_00d72188;
      unaff_EBP[0xe] = _DAT_00d72174;
      unaff_EBP[0x19] = (uint)-*(float *)(puVar5 + 4);
      iVar7 = extraout_ECX[0x9f];
      unaff_EBP[0x11] = *(uint *)(puVar5 + 4);
      if (iVar7 == 0) {
        uVar8 = 0;
      }
      else {
        uVar8 = *(uint *)(iVar7 + 4);
      }
      unaff_EBP[0x15] = uVar8;
      if (uVar8 != 0) {
        puStack_7c = (uint *)DAT_00e99828;
        puStack_80 = (uint *)0x6ab06c;
        piVar9 = (int *)(**(code **)(**(int **)(uVar8 + 0x24) + 0xc))();
        if (piVar9 != (int *)0x0) {
          puStack_7c = (uint *)0x6ab080;
          fVar14 = (float10)(**(code **)(*piVar9 + 0xf0))();
          unaff_EBP[0x16] = (uint)(float)fVar14;
          puStack_7c = (uint *)0x6ab08d;
          fVar14 = (float10)(**(code **)(*piVar9 + 0xf8))();
          unaff_EBP[0xe] = (uint)(float)fVar14;
          puStack_7c = (uint *)0x6ab09a;
          fVar14 = (float10)(**(code **)(*piVar9 + 0x118))();
          unaff_EBP[0x19] = (uint)(float)fVar14;
          puStack_7c = (uint *)0x6ab0a7;
          fVar14 = (float10)(**(code **)(*piVar9 + 0x110))();
          unaff_EBP[0x11] = (uint)(float)fVar14;
          puStack_7c = (uint *)0x6ab0b5;
          uVar8 = (**(code **)(*(int *)unaff_EBP[0x1c] + 0xc4))();
          if (uVar8 == unaff_EBP[0x14]) {
LAB_006ab0cd:
            puStack_7c = (uint *)0x0;
          }
          else {
            puStack_7c = (uint *)0x6ab0c4;
            cVar6 = (**(code **)(*piVar10 + 0x150))();
            if (cVar6 == '\0') goto LAB_006ab0cd;
            puStack_7c = (uint *)0x1;
          }
          iVar7 = *piVar9;
          *(double *)(unaff_EBP + 6) = (double)(float)extraout_ECX[0xac];
          puStack_80 = (uint *)0x6ab0e3;
          fVar14 = (float10)(**(code **)(iVar7 + 0x108))();
          if ((float10)*(double *)(unaff_EBP + 6) <= fVar14) {
            puStack_80 = (uint *)0x6ab125;
            uVar8 = (**(code **)(*(int *)unaff_EBP[0x1c] + 0xc4))();
            if (uVar8 == unaff_EBP[0x14]) {
LAB_006ab13d:
              puStack_80 = (uint *)0x0;
            }
            else {
              puStack_80 = (uint *)0x6ab134;
              cVar6 = (**(code **)(*piVar10 + 0x150))();
              if (cVar6 == '\0') goto LAB_006ab13d;
              puStack_80 = (uint *)0x1;
            }
            iVar7 = *piVar9;
            *(double *)(unaff_EBP + 6) = (double)(float)extraout_ECX[0xac];
            puStack_84 = (uint *)0x6ab153;
            fVar14 = (float10)(**(code **)(iVar7 + 0x100))();
            if (fVar14 <= (float10)*(double *)(unaff_EBP + 6)) goto LAB_006ab193;
            puStack_7c = (uint *)0x6ab168;
            uVar8 = (**(code **)(*(int *)unaff_EBP[0x1c] + 0xc4))();
            if (uVar8 == unaff_EBP[0x14]) {
LAB_006ab180:
              puStack_7c = (uint *)0x0;
            }
            else {
              puStack_7c = (uint *)0x6ab177;
              cVar6 = (**(code **)(*piVar10 + 0x150))();
              if (cVar6 == '\0') goto LAB_006ab180;
              puStack_7c = (uint *)0x1;
            }
            puStack_80 = (uint *)0x6ab18d;
            fVar14 = (float10)(**(code **)(*piVar9 + 0x100))();
          }
          else {
            puStack_80 = (uint *)0x6ab0f8;
            uVar8 = (**(code **)(*(int *)unaff_EBP[0x1c] + 0xc4))();
            if (uVar8 == unaff_EBP[0x14]) {
LAB_006ab110:
              puStack_80 = (uint *)0x0;
            }
            else {
              puStack_80 = (uint *)0x6ab107;
              cVar6 = (**(code **)(*piVar10 + 0x150))();
              if (cVar6 == '\0') goto LAB_006ab110;
              puStack_80 = (uint *)0x1;
            }
            puStack_84 = (uint *)0x6ab11d;
            fVar14 = (float10)(**(code **)(*piVar9 + 0x108))();
          }
          extraout_ECX[0xac] = (int)(float)fVar14;
        }
      }
LAB_006ab193:
      unaff_EBP[0x14] = (uint)ABS((float)unaff_EBP[0x1d]);
      fVar2 = _DAT_00dcadf8;
      if ((float)unaff_EBP[0x14] <= _DAT_00d7277c) {
        uVar8 = unaff_EBP[0x15];
        unaff_EBP[0x14] = (uint)((float)unaff_EBP[0x18] + (float)extraout_ECX[0xae]);
        fVar3 = (float)unaff_EBP[0x14];
        extraout_ECX[0xae] = (int)fVar3;
        if (uVar8 == 0) {
          if ((float)unaff_EBP[0x11] < fVar3 != ((float)unaff_EBP[0x11] == fVar3))
          goto LAB_006ab319;
          if (fVar3 <= (float)unaff_EBP[0x19]) goto LAB_006ab313;
        }
        else {
          unaff_EBP[0x15] = (uint)ABS((float)unaff_EBP[0x16]);
          if ((fVar2 < (float)unaff_EBP[0x15] != (fVar2 == (float)unaff_EBP[0x15])) &&
             (fVar2 < (float)unaff_EBP[0x15] != (fVar2 == (float)unaff_EBP[0x15]))) {
            extraout_ECX[0xae] = 0;
            goto LAB_006ab23c;
          }
          if (fVar3 + (float)extraout_ECX[0xa7] <= (float)unaff_EBP[0xe]) {
            if ((float)unaff_EBP[0x16] <= (float)extraout_ECX[0xa7] + fVar3) {
              if (((float)extraout_ECX[0xae] <= (float)unaff_EBP[0x11]) &&
                 ((float)unaff_EBP[0x19] < (float)extraout_ECX[0xae] !=
                  ((float)unaff_EBP[0x19] == (float)extraout_ECX[0xae]))) goto LAB_006ab237;
              goto LAB_006ab23c;
            }
            fVar3 = (float)unaff_EBP[0x16];
          }
          else {
            fVar3 = (float)unaff_EBP[0xe];
          }
          extraout_ECX[0xae] = (int)(fVar3 - (float)extraout_ECX[0xa7]);
        }
LAB_006ab237:
        unaff_EBP[0x12] = 0;
      }
      else if ((float)extraout_ECX[0xae] != 0.0) {
LAB_006ab313:
        fVar3 = (float)extraout_ECX[0xae];
LAB_006ab319:
        extraout_ECX[0xb0] = (int)fVar3;
      }
LAB_006ab23c:
      unaff_EBP[0x19] = extraout_ECX[0xb0];
      unaff_EBP[0x19] = (uint)ABS((float)unaff_EBP[0x19]);
      if (_DAT_00d259c4 < (float)unaff_EBP[0x19]) {
        puStack_7c = (uint *)extraout_ECX[0xb0];
        puStack_80 = (uint *)0x6ab272;
        fVar14 = (float10)FUN_0065b179();
        unaff_EBP[0x18] = (uint)(float)(fVar14 * (float10)*(float *)PTR_DAT_0111e378);
        puStack_7c = (uint *)extraout_ECX[0xb0];
        puStack_80 = (uint *)unaff_EBP[0x18];
        if ((float)unaff_EBP[0x18] <= 0.0) {
          puStack_84 = (uint *)0x6ab329;
          fVar14 = (float10)FUN_004873c3();
        }
        else {
          puStack_84 = (uint *)0x6ab2a3;
          fVar14 = (float10)FUN_0050104d();
        }
        unaff_EBP[0x18] = (uint)(float)fVar14;
        extraout_ECX[0xb0] = (int)((float)extraout_ECX[0xb0] - (float)unaff_EBP[0x18]);
        extraout_ECX[0xae] = (int)((float)extraout_ECX[0xae] - (float)unaff_EBP[0x18]);
        unaff_EBP[0x12] = (uint)((float)unaff_EBP[0x18] + (float)unaff_EBP[0x12]);
        fVar2 = _DAT_00dcadf8;
      }
      unaff_EBP[0x19] = (uint)((float)extraout_ECX[0xa7] + (float)unaff_EBP[0x12]);
      extraout_ECX[0xa7] = unaff_EBP[0x19];
      fVar3 = (float)_DAT_00dcadf0;
      fVar4 = _DAT_00dcade8;
      if (fVar2 < (float)unaff_EBP[0x19] != (fVar2 == (float)unaff_EBP[0x19])) {
        do {
          extraout_ECX[0xa7] = (int)((float)extraout_ECX[0xa7] - fVar3);
          fVar4 = _DAT_00dcade8;
        } while (fVar2 < (float)extraout_ECX[0xa7] != (fVar2 == (float)extraout_ECX[0xa7]));
      }
      while ((float)extraout_ECX[0xa7] <= fVar4) {
        extraout_ECX[0xa7] = (int)((float)extraout_ECX[0xa7] + fVar3);
      }
      if ((float)unaff_EBP[0x16] <= (float)extraout_ECX[0xa7]) {
        if ((float)unaff_EBP[0xe] < (float)extraout_ECX[0xa7]) {
          uVar8 = unaff_EBP[0xe];
          goto LAB_006ab3f6;
        }
      }
      else {
        uVar8 = unaff_EBP[0x16];
LAB_006ab3f6:
        extraout_ECX[0xa7] = uVar8;
      }
      puStack_7c = (uint *)0x6ab403;
      FUN_006a8e56();
      if (*(char *)((int)unaff_EBP + 0x5f) == '\0') {
        piVar9 = (int *)extraout_ECX[0x13];
        uVar8 = extraout_ECX[0x14];
        unaff_EBP[0x11] = uVar8;
        if (piVar9 == (int *)0x0) {
          puStack_7c = (uint *)0xdec76c;
          puStack_80 = (uint *)0x6ab428;
          __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
          puStack_80 = (uint *)0xdec778;
          unaff_EBP[-1] = 8;
          puStack_84 = (uint *)0x6ab43d;
          __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
          puStack_84 = unaff_EBP + -0x11;
          puStack_88 = (uint *)0x498;
          puStack_8c = unaff_EBP + -10;
          uStack_90 = 5;
          *(undefined1 *)(unaff_EBP + -1) = 9;
          uStack_94 = 0x6ab45b;
          FUN_00864e67();
          puStack_84 = (uint *)0x6ab466;
          FUN_0086527b();
          *(undefined1 *)(unaff_EBP + -1) = 8;
          puStack_84 = (uint *)0x6ab473;
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
          unaff_EBP[-1] = 0xffffffff;
          puStack_84 = (uint *)0x6ab480;
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        }
        iVar7 = extraout_ECX[0xd7];
        cVar6 = *(char *)(uVar8 + 0xfa);
        *(char *)(extraout_ECX + 0xd7) = cVar6;
        if (((char)iVar7 != '\0') && (cVar6 == '\0')) {
          puStack_7c = (uint *)0x6ab4a5;
          (**(code **)(extraout_ECX[0x67] + 0x48))();
        }
        if ((char)extraout_ECX[0xd7] == '\0') {
          if ((extraout_ECX[0xaa] == 3) || (extraout_ECX[0xab] == 3)) {
            extraout_ECX[0xab] = 0;
            goto LAB_006ab592;
          }
        }
        else if (extraout_ECX[0xaa] != 3) {
          puStack_7c = (uint *)0x6ab4c6;
          piVar10 = (int *)FUN_00465d6f();
          if (piVar10 != (int *)0x0) {
            puStack_7c = (uint *)0x0;
            puStack_80 = (uint *)0x6ab4d7;
            iVar7 = (**(code **)(*piVar10 + 0x7c))();
            if (iVar7 != 0) {
              puStack_7c = (uint *)0x6ab4e9;
              iVar11 = (**(code **)(**(int **)(iVar7 + 0x24) + 0x10))();
              if (iVar11 == DAT_00e99674) {
                puStack_7c = (uint *)0x6ab4f8;
                uVar8 = FUN_006edc7a();
                unaff_EBP[0x19] = uVar8;
                puStack_7c = (uint *)0x6ab506;
                cVar6 = (**(code **)(*(int *)(iVar7 + 0x1c4) + 0x5c))();
                if ((cVar6 != '\0') || (unaff_EBP[0x19] == 3)) {
                  if (unaff_EBP[0x19] == 3) {
                    puStack_7c = (uint *)0x6ab51d;
                    FUN_006ed75e();
                  }
                  puStack_7c = (uint *)0x6ab524;
                  puStack_7c = (uint *)FUN_006a8341();
                  unaff_EBP[0x19] = (uint)puStack_7c;
                  if (puStack_7c != (uint *)0x0) {
                    iVar7 = extraout_ECX[0x65];
                    *(undefined1 *)((int)extraout_ECX + 0x3d1) = 1;
                    *(undefined1 *)(extraout_ECX + 0xd7) = 0;
                    puStack_80 = (uint *)0x6ab548;
                    puStack_80 = (uint *)(**(code **)(iVar7 + 0x1bc))();
                    puStack_84 = (uint *)unaff_EBP[0x19];
                    puStack_88 = (uint *)0x6ab558;
                    (**(code **)(iVar7 + 0x80))();
                    *(undefined1 *)((int)extraout_ECX + 0x3d1) = 0;
                    *(undefined1 *)(extraout_ECX + 0xd7) = 1;
                  }
                }
              }
            }
          }
          extraout_ECX[0xab] = 3;
          *(undefined1 *)((int)extraout_ECX + 0x439) = 0;
LAB_006ab592:
          puStack_7c = (uint *)0x6ab59d;
          (**(code **)(extraout_ECX[0x67] + 0x48))();
        }
        puStack_7c = (uint *)0x6ab5a4;
        uVar8 = (**(code **)(*piVar9 + 0x58))();
        unaff_EBP[0x15] = uVar8;
        puStack_7c = (uint *)0x6ab5ae;
        iVar7 = FUN_006a8da4();
        puStack_7c = (uint *)(iVar7 + 0x20);
        unaff_EBP[0xe] = (uint)puStack_7c;
        puStack_80 = (uint *)0x6ab5bf;
        FUN_0044e15a();
        unaff_EBP[0xc] = 0;
        puStack_7c = (uint *)0x6ab5cc;
        FUN_004975df();
        puStack_80 = (uint *)0x6ab5d5;
        puStack_7c = (uint *)iVar7;
        FUN_0044e15a();
        unaff_EBP[2] = 0;
        puStack_7c = (uint *)0x6ab5e2;
        FUN_004975df();
        puStack_7c = (uint *)0x6ab5e9;
        FUN_006a83e6();
        if ((*(char *)(unaff_EBP[0x11] + 0xf9) != '\0') && ((float)unaff_EBP[0xf] != 0.0)) {
          puStack_7c = (uint *)0x6ab617;
          fVar14 = (float10)(**(code **)(*(int *)extraout_ECX[0x6a] + 0x264))();
          extraout_ECX[0x113] = (int)(float)fVar14;
          puStack_7c = (uint *)0x6ab62b;
          fVar14 = (float10)(**(code **)(*(int *)extraout_ECX[0x6a] + 0x274))();
          extraout_ECX[0x117] = (int)(float)fVar14;
          uVar8 = unaff_EBP[0x11];
          extraout_ECX[0xc9] = _DAT_00d2b0d4;
          if (*(float *)(uVar8 + 200) < (float)_DAT_00dee5c0) {
            extraout_ECX[200] = _DAT_00d2b088;
          }
          piVar10 = (int *)extraout_ECX[0x6a];
          unaff_EBP[8] = 0;
          puStack_7c = unaff_EBP + 0xb;
          unaff_EBP[9] = 0;
          unaff_EBP[10] = 0;
          puStack_80 = (uint *)0x6ab67c;
          fVar14 = (float10)FUN_0048f7d2();
          unaff_EBP[0x19] = (uint)(float)fVar14;
          puStack_7c = (uint *)0x6ab689;
          fVar14 = (float10)(**(code **)(*piVar10 + 0x220))();
          piVar10 = (int *)extraout_ECX[0x6a];
          unaff_EBP[0x19] = (uint)(float)(fVar14 * (float10)(float)unaff_EBP[0x19]);
          puStack_7c = unaff_EBP + 1;
          unaff_EBP[5] = (uint)((float)unaff_EBP[0xb] * (float)unaff_EBP[0x19]);
          unaff_EBP[6] = (uint)((float)unaff_EBP[0xc] * (float)unaff_EBP[0x19]);
          unaff_EBP[7] = (uint)((float)unaff_EBP[0xd] * (float)unaff_EBP[0x19]);
          unaff_EBP[8] = (uint)((float)unaff_EBP[5] + (float)unaff_EBP[8]);
          unaff_EBP[9] = (uint)((float)unaff_EBP[6] + (float)unaff_EBP[9]);
          unaff_EBP[10] = (uint)((float)unaff_EBP[7] + (float)unaff_EBP[10]);
          puStack_80 = (uint *)0x6ab6d7;
          fVar14 = (float10)FUN_0048f7d2();
          iVar7 = *piVar10;
          unaff_EBP[0x19] = (uint)(float)fVar14;
          puStack_7c = (uint *)0x6ab6e4;
          fVar14 = (float10)(**(code **)(iVar7 + 0x220))();
          unaff_EBP[0x19] = (uint)(float)(fVar14 * (float10)(float)unaff_EBP[0x19]);
          unaff_EBP[5] = (uint)((float)unaff_EBP[1] * (float)unaff_EBP[0x19]);
          unaff_EBP[6] = (uint)((float)unaff_EBP[2] * (float)unaff_EBP[0x19]);
          unaff_EBP[7] = (uint)((float)unaff_EBP[3] * (float)unaff_EBP[0x19]);
          unaff_EBP[8] = (uint)((float)unaff_EBP[5] + (float)unaff_EBP[8]);
          unaff_EBP[9] = (uint)((float)unaff_EBP[6] + (float)unaff_EBP[9]);
          unaff_EBP[10] = (uint)((float)unaff_EBP[7] + (float)unaff_EBP[10]);
          puStack_7c = (uint *)0x6ab728;
          FUN_0048f7f6();
          puStack_7c = (uint *)0x6ab72d;
          fVar14 = (float10)_CIsqrt();
          unaff_EBP[0x19] = (uint)(float)fVar14;
          iVar7 = *(int *)extraout_ECX[0x6a];
          unaff_EBP[0x15] = unaff_EBP[0x19];
          puStack_7c = (uint *)0x6ab744;
          fVar14 = (float10)(**(code **)(iVar7 + 0x220))();
          *(double *)(unaff_EBP + 6) = (double)fVar14;
          puStack_7c = (uint *)0x7;
          puStack_80 = (uint *)0x6ab750;
          fVar14 = (float10)FUN_006aa2b5();
          unaff_EBP[0x19] = (uint)(float)(fVar14 * (float10)*(double *)(unaff_EBP + 6));
          if ((float)unaff_EBP[0x19] < (float)unaff_EBP[0x15]) {
            unaff_EBP[0x19] = (uint)((float)unaff_EBP[0x19] / (float)unaff_EBP[0x15]);
            puStack_7c = (uint *)unaff_EBP[0x19];
            puStack_80 = (uint *)0x6ab77d;
            FUN_004975a8();
          }
          puStack_7c = (uint *)0x6ab78b;
          fVar14 = (float10)(**(code **)(*(int *)extraout_ECX[0x6a] + 0x21c))();
          iVar7 = *piVar9;
          unaff_EBP[9] = (uint)(float)(fVar14 * (float10)_DAT_00dee5b8);
          puStack_7c = (uint *)0x6ab7a1;
          puStack_7c = (uint *)FUN_0084f4ff();
          puStack_80 = (uint *)0x6ab7a6;
          (**(code **)(iVar7 + 200))();
          puStack_80 = unaff_EBP + 8;
          puStack_84 = (uint *)0x6ab7b1;
          (**(code **)(*piVar9 + 0x78))();
          puStack_84 = unaff_EBP + 8;
          puStack_88 = (uint *)0x6ab7bc;
          (**(code **)(*piVar9 + 0x5c))();
          unaff_EBP[0x19] =
               (uint)((float)extraout_ECX[0xf2] - *(float *)(extraout_ECX[0x6a] + 0x358));
          puStack_7c = (uint *)unaff_EBP[0x19];
          puStack_80 = (uint *)0x0;
          puStack_84 = (uint *)0x6ab7e4;
          fVar14 = (float10)FUN_004873c3();
          puStack_7c = (uint *)(float)fVar14;
          puStack_80 = (uint *)0x6ab7f3;
          FUN_0079e018();
        }
        if ((*(char *)(unaff_EBP[0x11] + 0xf9) == '\0') && ((char)extraout_ECX[0xd7] != '\x01')) {
          if ((char)extraout_ECX[0xde] == '\0') {
            piVar9 = (int *)unaff_EBP[0x1c];
            puStack_7c = (uint *)0x6ab8ac;
            iVar7 = (**(code **)(*piVar9 + 0xc4))();
            puStack_7c = (uint *)0x6ab8b8;
            iVar11 = (**(code **)(*piVar9 + 0xc4))();
            if (iVar7 == iVar11) {
              unaff_EBP[0x13] = 0;
            }
            puStack_7c = (uint *)unaff_EBP[0x1e];
            puStack_84 = (uint *)unaff_EBP[0x13];
            puStack_8c = (uint *)unaff_EBP[0x1d];
            uStack_90 = 1;
            goto LAB_006ab8e0;
          }
          puStack_7c = (uint *)unaff_EBP[0xe];
          puStack_80 = (uint *)0x6ab840;
          FUN_0044e15a();
          if (0.0 < (float)unaff_EBP[0xc]) {
            unaff_EBP[0xc] = 0;
            puStack_7c = (uint *)0x6ab857;
            FUN_004975df();
          }
          puStack_7c = (uint *)0x6ab869;
          fVar14 = (float10)(**(code **)(*(int *)extraout_ECX[0x6a] + 0x230))();
          unaff_EBP[0x1c] = (uint)(float)fVar14;
          iVar7 = *piVar9;
          puStack_7c = unaff_EBP + 1;
          unaff_EBP[1] = (uint)((float)unaff_EBP[0xb] * (float)unaff_EBP[0x1c]);
          unaff_EBP[2] = (uint)((float)unaff_EBP[0xc] * (float)unaff_EBP[0x1c]);
          unaff_EBP[3] = (uint)((float)unaff_EBP[0xd] * (float)unaff_EBP[0x1c]);
          puStack_80 = (uint *)0x6ab898;
          puStack_80 = (uint *)FUN_0084f4ff();
          puStack_84 = (uint *)0x6ab89d;
          (**(code **)(iVar7 + 0xa4))();
        }
        else {
          puStack_7c = (uint *)unaff_EBP[0x1e];
          puStack_84 = (uint *)unaff_EBP[0x13];
          puStack_8c = (uint *)unaff_EBP[0x1d];
          uStack_90 = 0;
LAB_006ab8e0:
          puStack_80 = unaff_EBP + 1;
          puStack_88 = unaff_EBP + 0xb;
          uStack_94 = 0x6ab8e7;
          FUN_006aa485();
        }
        puStack_7c = (uint *)_DAT_00dee5b4;
        puStack_80 = (uint *)_DAT_00dee5b0;
        unaff_EBP[0x1c] = (uint)((float)unaff_EBP[0x12] / (float)unaff_EBP[0x1e]);
        puStack_84 = (uint *)unaff_EBP[0x1c];
        puStack_88 = (uint *)0x6ab912;
        fVar14 = (float10)FUN_00406680();
        unaff_EBP[0x1c] = (uint)(float)fVar14;
        piVar9 = (int *)extraout_ECX[0x13];
        unaff_EBP[0xb] = 0;
        puStack_7c = unaff_EBP + 0xb;
        unaff_EBP[0xc] = unaff_EBP[0x1c];
        unaff_EBP[0xd] = 0;
        puStack_80 = (uint *)0x6ab92f;
        (**(code **)(*piVar9 + 0x6c))();
        *(undefined1 *)((int)unaff_EBP + 0x73) = 0;
        if (((*(char *)((int)unaff_EBP + 0x7f) != '\0') && (extraout_ECX[0xaa] == 2)) &&
           ((float)extraout_ECX[0x115] <= 0.0)) {
          iVar7 = *(int *)extraout_ECX[0x6a];
          *(undefined1 *)((int)unaff_EBP + 0x73) = 1;
          puStack_7c = (uint *)0x6ab965;
          fVar14 = (float10)(**(code **)(iVar7 + 0x268))();
          extraout_ECX[0x114] = (int)(float)fVar14;
          puStack_7c = (uint *)0x6ab975;
          fVar14 = (float10)(**(code **)(*(int *)extraout_ECX[0x6a] + 0x278))();
          extraout_ECX[0x118] = (int)(float)fVar14;
        }
        puStack_7c = (uint *)0x28;
        puStack_80 = (uint *)0x6ab988;
        fVar14 = (float10)FUN_005182d1();
        puStack_7c = (uint *)(uint)(*(byte *)((int)unaff_EBP + 0x73) |
                                   fVar14 != (float10)_DAT_00d259c4);
        puStack_80 = (uint *)unaff_EBP[4];
        puStack_84 = (uint *)0x6ab9ab;
        FUN_006a8661();
      }
      else {
        *(undefined1 *)(extraout_ECX + 0xd7) = 0;
        if (extraout_ECX[0xaa] != extraout_ECX[0xab]) {
          puStack_7c = (uint *)0x6aba08;
          (**(code **)(extraout_ECX[0x67] + 0x48))();
        }
      }
      puStack_7c = (uint *)0x6ab9b2;
      FUN_006a7a42();
      if (*unaff_EBP == 0) {
        piVar9 = extraout_ECX + 0x7f;
        unaff_EBP[0x1c] = 3;
        do {
          if (*piVar9 != 0) {
            puStack_7c = (uint *)0x6ab9d4;
            piVar10 = (int *)FUN_0050e7ad();
            if (piVar10 != (int *)0x0) {
              if ((*(char *)((int)unaff_EBP + 0x7f) == '\0') && ((char)unaff_EBP[4] == '\0')) {
                puStack_7c = (uint *)(extraout_ECX_00 & 0xffffff00);
              }
              else {
                puStack_7c = (uint *)0x1;
              }
              iVar7 = *piVar10;
              puVar12 = unaff_EBP + -0x8e;
              puVar13 = auStack_194;
              for (iVar11 = 0x46; iVar11 != 0; iVar11 = iVar11 + -1) {
                *puVar13 = *puVar12;
                puVar12 = puVar12 + 1;
                puVar13 = puVar13 + 1;
              }
              (**(code **)(iVar7 + 0x108))();
            }
          }
          piVar9 = piVar9 + 1;
          puVar12 = unaff_EBP + 0x1c;
          *puVar12 = *puVar12 - 1;
        } while (*puVar12 != 0);
      }
      goto LAB_006abac5;
    }
  }
  pcStack_78 = (char *)0x4;
  puStack_7c = (uint *)0x6aba45;
  fVar14 = (float10)FUN_005182d1();
  pcStack_78 = (char *)0x5;
  unaff_EBP[0x1c] = (uint)(float)(fVar14 * (float10)*(float *)PTR_DAT_0111e3c4);
  puStack_7c = (uint *)0x6aba5c;
  fVar14 = (float10)FUN_005182d1();
  unaff_EBP[0x1e] = (uint)(float)(fVar14 * (float10)*(float *)PTR_DAT_0111e3c8);
  pcStack_78 = (char *)_DAT_00d7218c;
  puStack_7c = (uint *)0x6aba78;
  FUN_006ae15d();
  pcStack_78 = (char *)_DAT_00d7218c;
  puStack_7c = (uint *)0x6aba8a;
  FUN_006ae15d();
  extraout_ECX[0xd4] = 0;
  extraout_ECX[0xd5] = 0;
  extraout_ECX[0xa7] = 0;
  extraout_ECX[0xb0] = 0;
  extraout_ECX[0xae] = (int)((float)unaff_EBP[0x1c] + (float)extraout_ECX[0xae]);
  extraout_ECX[0xac] = (int)((float)unaff_EBP[0x1e] + (float)extraout_ECX[0xac]);
  pcStack_78 = (char *)0x6abac5;
  FUN_006a8e56();
LAB_006abac5:
  ExceptionList = (void *)unaff_EBP[-3];
  return;
}


