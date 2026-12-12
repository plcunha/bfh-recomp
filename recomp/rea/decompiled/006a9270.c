// 006a9270 FUN_006a9270 [[006a9270, 006a9b95]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006a9270(void)

{
  float fVar1;
  float fVar2;
  char cVar3;
  undefined1 uVar4;
  uint uVar5;
  int *piVar6;
  undefined4 uVar7;
  int iVar8;
  int *piVar9;
  int *piVar10;
  undefined4 *puVar11;
  int *extraout_ECX;
  int iVar12;
  int unaff_EBP;
  float10 fVar13;
  undefined1 auStack_8c [8];
  undefined4 uStack_84;
  undefined4 uStack_80;
  undefined4 uStack_7c;
  undefined4 uStack_78;
  undefined4 uStack_74;
  int iStack_70;
  int iStack_6c;
  undefined *puStack_68;
  int *piStack_64;
  
  FUN_008adf27();
  uVar5 = *(uint *)(unaff_EBP + 100) >> 2;
  *(byte *)(unaff_EBP + 0x50) = (byte)uVar5 & 1;
  if ((uVar5 & 1) == 0) {
    iVar12 = 2;
    do {
      FUN_0079deec();
      iVar12 = iVar12 + -1;
    } while (iVar12 != 0);
  }
  cVar3 = FUN_006a615c();
  if ((((cVar3 != '\0') || (extraout_ECX[0xd] != 0)) || (iVar12 = extraout_ECX[0xaa], iVar12 == 2))
     || (*(undefined1 *)(unaff_EBP + 0x54) = 0, iVar12 == 1)) {
    *(undefined1 *)(unaff_EBP + 0x54) = 1;
  }
  piVar10 = extraout_ECX + 0x65;
  iVar12 = (**(code **)(*piVar10 + 0x10))();
  if (iVar12 != 0) {
    piVar6 = (int *)(**(code **)(*piVar10 + 0x10))();
    uVar7 = (**(code **)(*piVar10 + 0x10))();
    *(undefined4 *)(unaff_EBP + 0x48) = uVar7;
    iVar12 = (**(code **)(*piVar6 + 0xc4))();
    iVar8 = (**(code **)(**(int **)(unaff_EBP + 0x48) + 0x54))();
    if ((iVar12 != iVar8) && (0.0 < (float)extraout_ECX[0x117])) {
      extraout_ECX[0x117] = 0;
    }
  }
  piStack_64 = (int *)extraout_ECX[0x117];
  puStack_68 = *(undefined **)(unaff_EBP + 0x54);
  iStack_6c = 0x6a9344;
  FUN_0079e048();
  if (((char)extraout_ECX[0xdc] != '\0') && ((*(byte *)(unaff_EBP + 100) & 4) == 0)) {
    *(char *)(extraout_ECX + 0xdc) = '\0';
    func_0x00726337();
  }
  if ((0.0 < (float)extraout_ECX[0xbf]) && ((*(byte *)(unaff_EBP + 100) & 4) == 0)) {
    *(float *)(unaff_EBP + 0x54) = (float)extraout_ECX[0xbf] - *(float *)(unaff_EBP + 0x60);
    extraout_ECX[0xbf] = *(int *)(unaff_EBP + 0x54);
    if (*(float *)(unaff_EBP + 0x54) <= 0.0) {
      extraout_ECX[0xbc] = 0;
      extraout_ECX[0xbd] = 0;
      extraout_ECX[0xbe] = 0;
      extraout_ECX[0xbf] = 0;
    }
  }
  if (extraout_ECX[0xb3] != 0) {
    fVar13 = (float10)FUN_0048f7f6();
    if ((float10)_DAT_00d259c4 < fVar13) {
      puStack_68 = (undefined *)0xfffffffe;
      iStack_6c = 0x6a93de;
      piStack_64 = extraout_ECX + 0xbc;
      FUN_0087bdf5();
      extraout_ECX[0xbc] = 0;
      extraout_ECX[0xbd] = 0;
      extraout_ECX[0xbe] = 0;
    }
  }
  iVar12 = *piVar10;
  *(bool *)(unaff_EBP + 0x51) = extraout_ECX[0xd] != 0;
  iVar12 = (**(code **)(iVar12 + 0x10))();
  iVar8 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
  *(bool *)(unaff_EBP + 0x53) = iVar8 == iVar12;
  if (*(char *)(unaff_EBP + 0x51) == '\0') {
    (**(code **)(*extraout_ECX + 0x78))();
    piStack_64 = (int *)0x6a9424;
    FUN_00473d18();
    *(undefined4 *)(unaff_EBP + 0x40) = 0;
    *(undefined4 *)(unaff_EBP + 0x44) = 0x3f800000;
    *(undefined4 *)(unaff_EBP + 0x48) = 0;
    piStack_64 = (int *)0x6a943d;
    FUN_004128d2();
    piStack_64 = (int *)(unaff_EBP + 0x10);
    puStack_68 = (undefined *)0x6a944d;
    FUN_0084f458();
    piStack_64 = (int *)0x6a945b;
    (**(code **)(*extraout_ECX + 0x80))();
    piStack_64 = (int *)0x6a9463;
    iVar12 = (**(code **)(*(int *)extraout_ECX[0x13] + 0x58))();
    piVar6 = (int *)extraout_ECX[0x6a];
    *(double *)(unaff_EBP + 0x44) = (double)*(float *)(iVar12 + 4);
    piStack_64 = (int *)0x6a9477;
    (**(code **)(*piVar6 + 0x22c))();
    piStack_64 = (int *)0x6a948e;
    FUN_006a8c62();
    if ((extraout_ECX[0xaa] == 2) && (cVar3 = FUN_006a7223(), cVar3 == '\0')) {
      iVar12 = extraout_ECX[0xab];
      if ((iVar12 == 0) || (iVar12 == 1)) {
        if (((_DAT_0116f628 != (int *)0x0) && ((float)extraout_ECX[0x113] <= 0.0)) &&
           ((float)extraout_ECX[0x116] <= 0.0)) {
          fVar1 = *_DAT_0111e3ac;
          fVar2 = (float)_DAT_00d44520;
          piStack_64 = (int *)0x0;
          puStack_68 = (undefined *)0x0;
          iStack_6c = 1;
          iStack_70 = 0;
          uStack_74 = 0x4e;
          *(undefined4 **)(unaff_EBP + 0x54) = &uStack_80;
          *(float *)(unaff_EBP + 0x48) = (fVar2 / fVar1) * *(float *)(unaff_EBP + 0x60);
          uStack_80 = 0;
          uStack_7c = 0x3f800000;
          uStack_78 = 0;
          iVar12 = *_DAT_0116f628;
          uStack_84 = 0x6a9530;
          uVar7 = (**(code **)(*extraout_ECX + 0x60))();
          *(undefined1 **)(unaff_EBP + 0x54) = auStack_8c;
          FUN_0044e15a(uVar7);
          (**(code **)(iVar12 + 0xec))
                    (extraout_ECX,*(undefined4 *)(unaff_EBP + 0x48),0,0,0,0xffffffff,0,0,0);
        }
      }
      else {
        extraout_ECX[0xab] = 0;
      }
    }
  }
  *(undefined1 *)(unaff_EBP + 0x52) = 0;
  *(undefined1 *)(unaff_EBP + 0x4f) = 0;
  piVar6 = (int *)FUN_00465d6f();
  if (piVar6 != (int *)0x0) {
    piStack_64 = (int *)0x6a9578;
    iVar12 = (**(code **)(*piVar6 + 0x7c))();
    if (((iVar12 != 0) && (piVar6 = *(int **)(iVar12 + 0x24), piVar6 != (int *)0x0)) &&
       ((iVar12 = (**(code **)(*piVar6 + 0x10))(), iVar12 == _DAT_00e99674 &&
        ((char)piVar6[0xb5] != '\0')))) {
      *(undefined1 *)(unaff_EBP + 0x52) = 1;
    }
  }
  if (((*(char *)(unaff_EBP + 0x53) != '\0') &&
      (iVar12 = (**(code **)(*piVar10 + 0x10))(), iVar12 != 0)) &&
     ((*(char *)(unaff_EBP + 0x52) != '\0' ||
      ((cVar3 = FUN_006a5f62(), cVar3 == '\0' || (*(char *)((int)extraout_ECX + 0x439) != '\0'))))))
  {
    piVar6 = (int *)(**(code **)(*piVar10 + 0x10))();
    piStack_64 = (int *)0x6a95dd;
    (**(code **)(*piVar6 + 0x1e8))();
    piStack_64 = (int *)0x6a95e4;
    piVar6 = (int *)(**(code **)(*piVar10 + 0x10))();
    piStack_64 = (int *)0x6a95ee;
    cVar3 = (**(code **)(*piVar6 + 0x1f0))();
    if (cVar3 != '\0') {
      iVar12 = *extraout_ECX;
      piStack_64 = (int *)0x0;
      *(undefined1 *)(unaff_EBP + 0x4f) = 1;
      puStack_68 = (undefined *)0x6a9601;
      (**(code **)(iVar12 + 0x54))();
    }
  }
  iVar12 = (**(code **)(*piVar10 + 0x10))();
  if (iVar12 == 0) {
LAB_006a965d:
    iVar12 = (**(code **)(*piVar10 + 0x10))();
    if ((iVar12 != 0) && (extraout_ECX[0xd0] != 1)) {
      piStack_64 = (int *)0x6a9683;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      *(undefined4 *)(unaff_EBP + -4) = 0;
      piStack_64 = (int *)&UNK_00dec958;
      puStack_68 = (undefined *)0x6a9695;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
      puStack_68 = (undefined *)(unaff_EBP + -0x28);
      iStack_6c = 0x7c9;
      iStack_70 = unaff_EBP + -0x44;
      uStack_74 = 5;
      *(undefined1 *)(unaff_EBP + -4) = 1;
      uStack_78 = 0x6a96b3;
      iStack_6c = FUN_00864e67();
      iStack_6c = iStack_6c + 0x40;
      puStack_68 = &UNK_00dec8f0;
      *(undefined1 *)(unaff_EBP + -4) = 2;
      iStack_70 = 0x6a96c5;
      thunk_FUN_00402f3a();
      *(undefined1 *)(unaff_EBP + -4) = 1;
      puStack_68 = (undefined *)0x6a96d6;
      FUN_0086527b();
      *(undefined1 *)(unaff_EBP + -4) = 0;
      puStack_68 = (undefined *)0x6a96e3;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      puStack_68 = (undefined *)0x6a96f0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
  }
  else {
    iVar12 = (**(code **)(*piVar10 + 0x10))();
    iVar8 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
    if (iVar12 != iVar8) goto LAB_006a965d;
    piVar6 = (int *)(**(code **)(*piVar10 + 0x10))();
    uVar4 = (**(code **)(*piVar6 + 0x1f0))();
    piVar6 = (int *)extraout_ECX[0x11];
    *(undefined1 *)(unaff_EBP + 0x53) = uVar4;
    (**(code **)(*piVar6 + 0x7c))();
    piStack_64 = (int *)0x6a9658;
    FUN_00726317();
  }
  if ((int *)extraout_ECX[0x99] != (int *)0x0) {
    piStack_64 = (int *)(uint)(extraout_ECX[0xd0] != 1);
    puStack_68 = (undefined *)0x6a9716;
    (**(code **)(*(int *)extraout_ECX[0x99] + 0x54))();
    if ((*(byte *)(unaff_EBP + 100) & 4) == 0) {
      fVar1 = (float)extraout_ECX[0xe2];
      if (!NAN(fVar1) && 0.0 < fVar1 != (fVar1 == 0.0)) {
        extraout_ECX[0xe2] = 0x3f800000;
        puStack_68 = (undefined *)0x6a9744;
        piVar6 = (int *)(**(code **)(*piVar10 + 0x10))();
        if (piVar6 != (int *)0x0) {
          puStack_68 = (undefined *)0x6a9758;
          (**(code **)(*piVar6 + 0x2c0))();
          if (0.0 < (float)extraout_ECX[0x11a]) {
            *(int *)(unaff_EBP + 0x54) = *piVar6 + 0x430;
            puStack_68 = (undefined *)0x6a9776;
            fVar13 = (float10)FUN_00864982();
            *(float *)(unaff_EBP + 0x48) = (float)(fVar13 - (float10)(float)extraout_ECX[0x11a]);
            puStack_68 = *(undefined **)(unaff_EBP + 0x48);
            iStack_6c = 0x6a978d;
            (*(code *)**(undefined4 **)(unaff_EBP + 0x54))();
          }
          if (0.0 < (float)extraout_ECX[0x11a]) {
            *(int *)(unaff_EBP + 0x54) = *piVar6 + 0x42c;
            puStack_68 = (undefined *)0x6a97ad;
            fVar13 = (float10)FUN_00864982();
            *(float *)(unaff_EBP + 0x48) = (float)(fVar13 - (float10)(float)extraout_ECX[0x11a]);
            puStack_68 = *(undefined **)(unaff_EBP + 0x48);
            iStack_6c = 0x6a97c4;
            (*(code *)**(undefined4 **)(unaff_EBP + 0x54))();
          }
          extraout_ECX[0xe2] = 0x3f800000;
        }
        puStack_68 = (undefined *)0x3f800000;
        iStack_6c = 0;
        iStack_70 = extraout_ECX[0xe2];
        uStack_74 = 0x6a97eb;
        fVar13 = (float10)FUN_00406680();
        extraout_ECX[0xe2] = (int)(float)fVar13;
      }
      if (0.0 < (float)extraout_ECX[0xb6]) {
        *(float *)(unaff_EBP + 0x54) = (float)extraout_ECX[0xb6] - *(float *)(unaff_EBP + 0x60);
        extraout_ECX[0xb6] = *(int *)(unaff_EBP + 0x54);
        if (*(float *)(unaff_EBP + 0x54) <= 0.0) {
          puStack_68 = (undefined *)0x6a9828;
          func_0x00723b76();
        }
      }
      if (0.0 < (float)extraout_ECX[0xb5]) {
        *(float *)(unaff_EBP + 0x54) = (float)extraout_ECX[0xb5] - *(float *)(unaff_EBP + 0x60);
        extraout_ECX[0xb5] = *(int *)(unaff_EBP + 0x54);
        if (*(float *)(unaff_EBP + 0x54) <= 0.0) {
          extraout_ECX[0xb5] = 0;
          piVar6 = extraout_ECX + 0x93;
          *(undefined4 *)(unaff_EBP + 0x54) = 3;
          do {
            puStack_68 = (undefined *)*piVar6;
            if (puStack_68 != (undefined *)0xffffffff) {
              iStack_6c = 0x6a987c;
              (**(code **)(extraout_ECX[0x66] + 0x14))();
              iStack_6c = 0x6a9883;
              piVar9 = (int *)FUN_004753e9();
              iStack_6c = 0x6a988a;
              (**(code **)(*piVar9 + 0x28))();
            }
            piVar6 = piVar6 + 1;
            piVar9 = (int *)(unaff_EBP + 0x54);
            *piVar9 = *piVar9 + -1;
          } while (*piVar9 != 0);
        }
      }
    }
    puStack_68 = (undefined *)0x6a98a4;
    cVar3 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if ((cVar3 != '\0') && (iVar12 = (**(code **)(*piVar10 + 0x10))(), iVar12 != 0)) {
      piVar6 = (int *)(**(code **)(*piVar10 + 0x10))();
      cVar3 = (**(code **)(*piVar6 + 0x134))();
      if ((cVar3 != '\0') && (cVar3 = FUN_00724e15(), cVar3 != '\0')) {
        iVar12 = *_DAT_0116f628;
        puStack_68 = (undefined *)0x6a98ea;
        piStack_64 = extraout_ECX;
        puStack_68 = (undefined *)(**(code **)(*piVar10 + 0x10))();
        iStack_6c = extraout_ECX[0x99];
        iStack_70 = 0x6a98f9;
        (**(code **)(iVar12 + 0x108))();
      }
    }
  }
  if (*(char *)(unaff_EBP + 0x4f) == '\0') {
    piStack_64 = (int *)0x2;
    puStack_68 = (undefined *)0x6a990b;
    (**(code **)(*extraout_ECX + 0x54))();
  }
  if ((*(byte *)(extraout_ECX + 5) & 1) != 0) goto LAB_006a9b81;
  FUN_006a8504();
  piStack_64 = *(int **)(unaff_EBP + 0x60);
  puStack_68 = (undefined *)0x6a992d;
  FUN_00780e5a();
  if (((char)extraout_ECX[0x91] != '\0') || (extraout_ECX[0xb3] != 0)) {
    piStack_64 = (int *)0x6a9958;
    piVar6 = (int *)(**(code **)(**(int **)(*(int *)extraout_ECX[0x8f] + 0x10) + 0xc))();
    if (piVar6 != (int *)0x0) {
      piStack_64 = *(int **)(unaff_EBP + 0x60);
      puStack_68 = (undefined *)0x6a9970;
      (**(code **)(*piVar6 + 0xa8))();
    }
    if (extraout_ECX[0xb3] != 0) {
      if (*(char *)(unaff_EBP + 0x50) == '\0') {
        if (extraout_ECX[0x119] == 0) {
          piStack_64 = (int *)0x6a9996;
          cVar3 = (**(code **)(*piVar10 + 0x18))();
          if (((cVar3 != '\0') &&
              (piVar6 = (int *)(**(code **)(*piVar10 + 0x10))(), piVar6 != (int *)0x0)) &&
             (cVar3 = (**(code **)(*piVar6 + 0x134))(), cVar3 != '\0')) {
            iVar12 = FUN_008649c7();
            iVar8 = FUN_008ae646();
            extraout_ECX[0x119] = iVar12 - iVar8;
          }
        }
        if ((0 < extraout_ECX[0x119]) && (iVar12 = FUN_008649c7(), extraout_ECX[0x119] <= iVar12)) {
          extraout_ECX[0x119] = -1;
          piVar10 = (int *)(**(code **)(*piVar10 + 0x4c))();
          if (piVar10 != (int *)0x0) {
            piStack_64 = (int *)0x6a9a0f;
            (**(code **)(*piVar10 + 0x4c))();
          }
        }
        puVar11 = (undefined4 *)func_0x0087b3c6();
        if (puVar11 != (undefined4 *)0x0) {
          piStack_64 = (int *)0x0;
          puStack_68 = (undefined *)*puVar11;
          iStack_6c = 0x6a9a3f;
          FUN_00406680();
          piStack_64 = (int *)puVar11[1];
          puStack_68 = (undefined *)0x6a9a4d;
          func_0x00878a0e();
        }
        piStack_64 = *(int **)(unaff_EBP + 0x60);
        puStack_68 = (undefined *)0x6a9a61;
        FUN_00878bee();
      }
      goto LAB_006a9b81;
    }
  }
  if (*(char *)(unaff_EBP + 0x51) == '\0') {
    (**(code **)(*extraout_ECX + 0x78))();
    piStack_64 = (int *)0x6a9a7c;
    FUN_00473d18();
    *(undefined4 *)(unaff_EBP + 0x40) = 0;
    *(undefined4 *)(unaff_EBP + 0x44) = 0x3f800000;
    *(undefined4 *)(unaff_EBP + 0x48) = 0;
    piStack_64 = (int *)0x6a9a95;
    FUN_004128d2();
    piStack_64 = (int *)(unaff_EBP + 0x10);
    puStack_68 = (undefined *)0x6a9aa5;
    FUN_0084f458();
    piStack_64 = (int *)0x6a9ab3;
    (**(code **)(*extraout_ECX + 0x80))();
  }
  if (*(char *)(unaff_EBP + 0x50) == '\0') {
    piStack_64 = *(int **)(unaff_EBP + 0x60);
    *(undefined4 *)(unaff_EBP + 100) = 0xffffffff;
    puStack_68 = (undefined *)0x6a9ad3;
    FUN_00878bee();
    iVar12 = (**(code **)(extraout_ECX[0x67] + 0x8c))();
    if (iVar12 == 0) {
      piStack_64 = (int *)0x157c;
      puStack_68 = (undefined *)0x6a9af4;
      func_0x006a7ff7();
    }
  }
  iVar12 = extraout_ECX[0x14];
  *(int *)(unaff_EBP + 0x60) = iVar12;
  if (iVar12 != 0) {
    if (*(char *)(iVar12 + 0xf9) != '\0') {
      *(undefined1 *)((int)extraout_ECX + 0x46d) = 1;
    }
    piVar10 = (int *)(**(code **)(*piVar10 + 0x10))();
    if (*(char *)(iVar12 + 0xf9) == '\0') {
      if (piVar10 != (int *)0x0) {
        cVar3 = (**(code **)(*piVar10 + 0x7c))();
        if (cVar3 == '\0') goto LAB_006a9b4f;
        iVar12 = (**(code **)(*piVar10 + 0x54))();
        if (iVar12 != 0) {
          iVar12 = (**(code **)(*piVar10 + 0x54))();
          iVar12 = (**(code **)(**(int **)(iVar12 + 0x24) + 0x10))();
          if (iVar12 == _DAT_00e99880) goto LAB_006a9b4f;
        }
      }
    }
    else {
LAB_006a9b4f:
      FUN_008788d3();
    }
    (**(code **)(**(int **)(unaff_EBP + 0x60) + 0x1c))();
  }
  cVar3 = (**(code **)(*_DAT_0116f628 + 0x158))();
  if (cVar3 != '\0') {
    iVar12 = FUN_006a8a89();
    extraout_ECX[0x110] = iVar12;
  }
LAB_006a9b81:
  ExceptionList = *(void **)(unaff_EBP + -0xc);
  return;
}


