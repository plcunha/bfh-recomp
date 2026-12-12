// 00734452 FUN_00734452 [[00734452, 00735bfe]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00734452(void)

{
  uint *puVar1;
  uint uVar2;
  undefined1 uVar3;
  char cVar4;
  int iVar5;
  int iVar6;
  float *pfVar7;
  float *pfVar8;
  int *piVar9;
  int iVar10;
  float fVar11;
  int iVar12;
  int *piVar13;
  int extraout_ECX;
  int iVar14;
  int unaff_EBP;
  float *pfVar15;
  float10 fVar16;
  float10 fVar17;
  float10 extraout_ST0;
  float10 extraout_ST0_00;
  undefined4 uVar18;
  undefined4 uVar19;
  
  FUN_008adf27(0x80);
  *(int *)(unaff_EBP + -0x1c) = extraout_ECX;
  iVar14 = *(int *)(unaff_EBP + 8);
  iVar5 = FUN_0058ece1(1);
  puVar1 = (uint *)(extraout_ECX + 0x68);
  *puVar1 = *puVar1 + 1;
  if (iVar5 == 1) {
    if (1 < *puVar1) {
      fVar16 = (float10)(**(code **)(*_DAT_011df2c0 + 0x14))();
      *(double *)(extraout_ECX + 0x60) = (double)fVar16;
      iVar6 = FUN_008ae646();
      *(int *)(extraout_ECX + 0x6c) = iVar6;
      iVar5 = *(int *)(_DAT_011dc64c + 0x58);
      *puVar1 = 0;
      *(int *)(extraout_ECX + 0x6c) = iVar5 + iVar6;
    }
    uVar19 = *(undefined4 *)(*(int *)(extraout_ECX + 0x48) + 0x44);
    uVar18 = *(undefined4 *)(*(int *)(extraout_ECX + 0x48) + 0x94);
    *(undefined4 *)(unaff_EBP + -0x18) = 0;
    *(undefined4 *)(unaff_EBP + -0x20) = uVar19;
    *(undefined4 *)(unaff_EBP + -0x24) = uVar18;
    uVar3 = FUN_0064dd45(*(undefined4 *)(unaff_EBP + 0x10));
    uVar19 = *(undefined4 *)(extraout_ECX + 0x3c);
    *(undefined1 *)(unaff_EBP + 0x10) = uVar3;
    pfVar7 = (float *)func_0x0073201a(uVar19);
    iVar5 = extraout_ECX;
    if (*(int *)(extraout_ECX + 0x38) != *(int *)(extraout_ECX + 0x3c)) {
      pfVar8 = (float *)FUN_00731ffb(*(int *)(extraout_ECX + 0x38));
      pfVar15 = pfVar7;
      for (iVar14 = 0x30; iVar14 != 0; iVar14 = iVar14 + -1) {
        *pfVar15 = *pfVar8;
        pfVar8 = pfVar8 + 1;
        pfVar15 = pfVar15 + 1;
      }
      iVar5 = *(int *)(unaff_EBP + -0x1c);
      iVar14 = *(int *)(unaff_EBP + 8);
    }
    *pfVar7 = *(float *)(unaff_EBP + 0xc);
    if (*(int *)(iVar14 + 0x38) == 1) {
      uVar19 = *(undefined4 *)(iVar14 + 0x10);
    }
    else {
      uVar19 = *(undefined4 *)(iVar14 + 0x14);
    }
    *(undefined4 *)(iVar5 + 0x34) = uVar19;
    if (*(int *)(unaff_EBP + 0x18) == _DAT_00e5f3b4) {
      uVar19 = 0x14;
    }
    else {
      iVar6 = FUN_0058ece1(1);
      if (iVar6 == 1) {
        uVar19 = 7;
      }
      else {
        uVar19 = 0x10;
      }
    }
    FUN_008139bb(unaff_EBP + -0x18,uVar19);
    if (*(char *)(iVar14 + 0x20) == '\0') {
      *(int *)(unaff_EBP + -0x2c) = unaff_EBP + -0x18;
      *(int *)(unaff_EBP + -0x28) = iVar14;
      if ((*(uint *)(unaff_EBP + -0x18) & 0x100) != 0) {
        func_0x00731dd6(0x100,pfVar7 + 0x17,8);
        func_0x00731dd6(0x100,pfVar7 + 0x19,1);
        if (*(int *)(unaff_EBP + -0x20) != 0) {
          (**(code **)(**(int **)(unaff_EBP + -0x20) + 0x13c))(pfVar7[0x19]);
          iVar6 = **(int **)(unaff_EBP + -0x20);
          *(int *)(unaff_EBP + 0xc) = iVar6;
          fVar16 = (float10)(**(code **)(iVar6 + 0xa8))();
          fVar17 = (float10)(int)pfVar7[0x17];
          if ((int)pfVar7[0x17] < 0) {
            fVar17 = fVar17 + (float10)_DAT_00d26090;
          }
          *(float *)(unaff_EBP + 8) = (float)((fVar17 / (float10)_DAT_00df3590) * fVar16);
          (**(code **)(*(int *)(unaff_EBP + 0xc) + 0x38))(*(undefined4 *)(unaff_EBP + 8));
        }
      }
      *(undefined4 *)(unaff_EBP + 0xc) = *(undefined4 *)(iVar5 + 0x48);
      if (((*(uint *)(unaff_EBP + -0x18) & 0x4000) != 0) &&
         (func_0x00735e8d(0x4000,pfVar7 + 0x2e,5,_DAT_00d2b0b0), *(int *)(unaff_EBP + -0x24) != 0))
      {
        (**(code **)(**(int **)(unaff_EBP + -0x24) + 0x6c))(pfVar7[0x2e],_DAT_00d2b170);
      }
      if ((*(uint *)(unaff_EBP + -0x18) & 0x8000) != 0) {
        iVar6 = FUN_0058ece1(1);
        cVar4 = '\x01' - (iVar6 != 1);
        iVar6 = *(int *)(unaff_EBP + 0xc);
        *(char *)(unaff_EBP + 8) = cVar4;
        *(char *)(pfVar7 + 0x2f) = cVar4;
        if (iVar6 != 0) {
          (**(code **)(*(int *)(*(int *)(unaff_EBP + 0xc) + 0x194) + 0x14c))
                    (*(undefined4 *)(unaff_EBP + 8));
        }
        piVar9 = (int *)(**(code **)(*(int *)(*(int *)(unaff_EBP + 0xc) + 0x194) + 0x10))();
        *(int **)(unaff_EBP + 8) = piVar9;
        if (piVar9 != (int *)0x0) {
          uVar19 = (**(code **)(*piVar9 + 0x54))();
          *(undefined4 *)(unaff_EBP + -0x24) = uVar19;
          iVar6 = (**(code **)(**(int **)(unaff_EBP + 8) + 0xc4))();
          if ((iVar6 != *(int *)(unaff_EBP + -0x24)) &&
             (piVar9 = (int *)FUN_00465d6f(), piVar9 != (int *)0x0)) {
            (**(code **)(*piVar9 + 0x14c))(*(undefined1 *)(pfVar7 + 0x2f));
          }
        }
      }
      func_0x00731dfb(0x200,pfVar7 + 0x15,0,6);
      func_0x00731dfb(0x200,pfVar7 + 0x16,0,6);
      *(undefined4 *)(unaff_EBP + -0x4c) = 0;
      *(undefined4 *)(unaff_EBP + -0x48) = 0;
      *(undefined4 *)(unaff_EBP + -0x44) = 0;
      iVar6 = FUN_0058ece1(1);
      if (iVar6 == 1) {
        FUN_00735de8(1,pfVar7 + 2,_DAT_00e18ce0);
        fVar16 = (float10)(**(code **)(*_DAT_011d8368 + 0x80))
                                    (pfVar7[2],pfVar7[4],unaff_EBP + -0x4c,unaff_EBP + -0xd);
        *(float *)(unaff_EBP + 8) = (float)fVar16;
        pfVar7[3] = *(float *)(unaff_EBP + 8) + (float)_DAT_00d2b090;
      }
      else {
        FUN_00735db3(1,pfVar7 + 2,_DAT_00e18ce0);
      }
      (**(code **)(*_DAT_011d8368 + 0x80))(pfVar7[2],pfVar7[4],unaff_EBP + -0x4c,unaff_EBP + -0xd);
      if (*(int *)(unaff_EBP + 0x18) == _DAT_00e5f3b4) {
        FUN_00732fab(iVar14,pfVar7,unaff_EBP + -0x2c);
      }
      else {
        FUN_00736026(2,pfVar7 + 0x11,0xc,_DAT_00dcadf8);
        FUN_00736026(4,pfVar7 + 0x12,0xc,_DAT_00d4a2d0);
        FUN_00736026(8,pfVar7 + 0x13,0xc,_DAT_00dcae18);
        FUN_00736026(0x10,pfVar7 + 0x14,0xc,_DAT_00d4a2d0);
      }
      *(undefined4 *)(unaff_EBP + 0x18) = 0;
      *(float **)(unaff_EBP + -0x38) = pfVar7 + 0x27;
      *(float **)(unaff_EBP + 8) = pfVar7 + 0x27;
      do {
        uVar19 = FUN_0058ecfc(0,3);
        *(undefined4 *)(*(int *)(unaff_EBP + 8) + -0xc) = uVar19;
        uVar19 = FUN_0058ecfc(0,1);
        **(undefined4 **)(unaff_EBP + 8) = uVar19;
        iVar10 = FUN_0058ece1(1);
        iVar6 = *(int *)(unaff_EBP + 0x18);
        *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 4;
        *(int *)(unaff_EBP + 0x18) = *(int *)(unaff_EBP + 0x18) + 1;
        iVar12 = *(int *)(unaff_EBP + 0x18);
        *(char *)((int)pfVar7 + iVar6 + 0x8b) = '\x01' - (iVar10 != 1);
      } while (iVar12 < 3);
      iVar6 = FUN_0058ece1(1);
      *(char *)((int)pfVar7 + 0x89) = '\x01' - (iVar6 != 1);
      iVar6 = FUN_0058ece1(1);
      uVar19 = _DAT_00d6fb54;
      *(char *)((int)pfVar7 + 0x8a) = '\x01' - (iVar6 != 1);
      FUN_00736026(0x20,pfVar7 + 0x1a,10,uVar19);
      FUN_00736026(0x40,pfVar7 + 0x1b,10,_DAT_00d6fb54);
      iVar6 = FUN_0058ece1(1);
      *(char *)(pfVar7 + 0x2c) = '\x01' - (iVar6 != 1);
      *(float **)(unaff_EBP + 8) = pfVar7 + 0x1c;
      *(undefined4 *)(unaff_EBP + 0x18) = 3;
      do {
        uVar18 = 1;
        uVar19 = (**(code **)(*(int *)(*(int *)(*(int *)(iVar5 + 0x48) + 0x24) + 0x2a4) + 0x10))(1);
        FUN_00731e24(0x80,*(undefined4 *)(unaff_EBP + 8),0xffffffff,uVar19,uVar18);
        *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 4;
        piVar9 = (int *)(unaff_EBP + 0x18);
        *piVar9 = *piVar9 + -1;
      } while (*piVar9 != 0);
      *(float **)(unaff_EBP + -0x34) = pfVar7 + 0x1f;
      func_0x00731dd6(0x400,pfVar7 + 0x1f,2);
      cVar4 = func_0x00731dfb(0x800,pfVar7 + 0x2a,0,0xff);
      if ((cVar4 != '\0') && (pfVar7[0x2a] != 0.0)) {
        fVar16 = (float10)FUN_00593e00(0xc);
        pfVar7[0x2b] = (float)fVar16;
      }
      *(float **)(unaff_EBP + -0x40) = pfVar7 + 0x2d;
      func_0x00731dfb(0x2000,pfVar7 + 0x2d,0,0xf);
      if (*(int *)(iVar14 + 0x38) == 1) {
        iVar6 = *(int *)(iVar14 + 0x10);
      }
      else {
        iVar6 = *(int *)(iVar14 + 0x14);
      }
      _DAT_011d3a18 = _DAT_011d3a18 + (iVar6 - *(int *)(iVar5 + 0x34));
      if (*(char *)(iVar14 + 0x20) != '\0') goto LAB_00734563;
      fVar11 = (float)(**(code **)(*(int *)(*(int *)(iVar5 + 0x48) + 0x19c) + 0x8c))();
      if (pfVar7[0x2a] != fVar11) {
        if ((fVar11 != 0.0) && (iVar14 = FUN_004f5213(), iVar14 != 0)) {
          if (*(int *)(iVar5 + 0x48) == 0) {
            iVar14 = 0;
          }
          else {
            iVar14 = *(int *)(iVar5 + 0x48) + 0x19c;
          }
          FUN_006c6364(iVar14);
        }
        uVar19 = FUN_00851232();
        FUN_00473d18(uVar19);
        FUN_004128d2(pfVar7 + 2);
        func_0x00732099(*(undefined4 *)(unaff_EBP + 0x10));
        if ((pfVar7[0x2a] != 0.0) && (iVar14 = FUN_004f5213(), iVar14 != 0)) {
          if (*(int *)(iVar5 + 0x48) == 0) {
            iVar14 = 0;
          }
          else {
            iVar14 = *(int *)(iVar5 + 0x48) + 0x19c;
          }
          FUN_006c7d76(iVar14);
        }
      }
      cVar4 = *(char *)(unaff_EBP + 0x10);
      iVar14 = *(int *)(unaff_EBP + 0xc);
      *(undefined1 *)(iVar14 + 0x3d1) = 1;
      *(undefined4 *)(unaff_EBP + 8) = *(undefined4 *)(*(int *)(iVar5 + 0x48) + 0x4c);
      if (cVar4 != '\0') {
        iVar6 = (**(code **)(*(int *)(iVar14 + 0x19c) + 0x8c))();
        if (iVar6 != 0) {
          fVar11 = pfVar7[0x2b];
          iVar6 = iVar14 + 0x19c;
          FUN_004f5213(iVar6,fVar11);
          FUN_006c7218(iVar6,fVar11);
        }
        if ((*(int *)(*(int *)(iVar5 + 0x48) + 0x34) == 0) && (*(int *)(iVar14 + 0x2cc) == 0)) {
          uVar19 = FUN_00851232();
          FUN_00473d18(uVar19);
          FUN_004128d2(pfVar7 + 2);
          func_0x00732099(1);
        }
        if ((*(byte *)(unaff_EBP + -0x18) & 2) != 0) {
          *(float *)(iVar14 + 0x29c) = pfVar7[0x11];
        }
        if ((*(byte *)(unaff_EBP + -0x18) & 4) != 0) {
          *(float *)(iVar14 + 0x2b8) = pfVar7[0x12];
        }
        if ((*(byte *)(unaff_EBP + -0x18) & 8) != 0) {
          *(float *)(iVar14 + 0x2c0) = pfVar7[0x13];
        }
        if ((*(byte *)(unaff_EBP + -0x18) & 0x10) != 0) {
          *(float *)(iVar14 + 0x2b0) = pfVar7[0x14];
        }
        if ((*(uint *)(unaff_EBP + -0x18) & 0x200) != 0) {
          *(float *)(iVar14 + 0x2a8) = pfVar7[0x15];
          *(float *)(iVar14 + 0x2ac) = pfVar7[0x16];
        }
        if (*(int *)(unaff_EBP + 8) != 0) {
          cVar4 = (**(code **)(**(int **)(unaff_EBP + 8) + 0x164))();
          if (cVar4 != '\0') {
            uVar2 = *(uint *)(iVar5 + 0x28);
            *(undefined4 *)(unaff_EBP + 0x18) = 0;
            if (((1 < uVar2) &&
                (pfVar8 = (float *)FUN_00731ffb(*(int *)(iVar5 + 0x3c) - 1U & 3),
                pfVar8 != (float *)0x0)) &&
               (*(float *)(unaff_EBP + 0x10) = *pfVar7 - *pfVar8,
               extraout_ST0 < (float10)*(float *)(unaff_EBP + 0x10))) {
              *(float *)(unaff_EBP + 0x10) = *(float *)(unaff_EBP + 0x10) / (float)_DAT_00d2b180;
              *(float *)(unaff_EBP + 0x18) =
                   (pfVar7[0x11] - pfVar8[0x11]) / *(float *)(unaff_EBP + 0x10);
            }
            (**(code **)(**(int **)(unaff_EBP + 8) + 0x5c))(pfVar7 + 5);
            *(undefined4 *)(unaff_EBP + -0x30) = 0;
            iVar6 = **(int **)(unaff_EBP + 8);
            *(undefined4 *)(unaff_EBP + -0x2c) = *(undefined4 *)(unaff_EBP + 0x18);
            *(undefined4 *)(unaff_EBP + -0x28) = 0;
            (**(code **)(iVar6 + 0x6c))(unaff_EBP + -0x30);
          }
          if ((*(uint *)(unaff_EBP + -0x18) & 0x20000) != 0) {
            (**(code **)(**(int **)(unaff_EBP + 8) + 0x78))(pfVar7 + 8);
          }
          if ((*(uint *)(unaff_EBP + -0x18) & 0x40000) != 0) {
            (**(code **)(**(int **)(unaff_EBP + 8) + 0x8c))(pfVar7 + 0xb);
          }
          if ((*(uint *)(unaff_EBP + -0x18) & 0x80000) != 0) {
            (**(code **)(**(int **)(unaff_EBP + 8) + 200))(pfVar7 + 0xe);
          }
          iVar6 = **(int **)(unaff_EBP + 8);
          *(undefined4 *)(unaff_EBP + -0x30) = 0;
          *(undefined4 *)(unaff_EBP + -0x2c) = 0;
          *(undefined4 *)(unaff_EBP + -0x28) = 0;
          (**(code **)(iVar6 + 0x94))(unaff_EBP + -0x30);
          *(undefined4 *)(unaff_EBP + -0x30) = 0;
          iVar6 = **(int **)(unaff_EBP + 8);
          *(undefined4 *)(unaff_EBP + -0x2c) = 0;
          *(undefined4 *)(unaff_EBP + -0x28) = 0;
          (**(code **)(iVar6 + 0x6c))(unaff_EBP + -0x30);
          *(undefined4 *)(unaff_EBP + -0x30) = 0;
          iVar6 = **(int **)(unaff_EBP + 8);
          *(undefined4 *)(unaff_EBP + -0x2c) = 0;
          *(undefined4 *)(unaff_EBP + -0x28) = 0;
          (**(code **)(iVar6 + 0x84))(unaff_EBP + -0x30);
        }
        if ((*(byte *)(unaff_EBP + -0x18) & 0x20) != 0) {
          *(float *)(iVar14 + 0x2a4) = pfVar7[0x1a];
        }
        if ((*(byte *)(unaff_EBP + -0x18) & 0x40) != 0) {
          *(float *)(iVar14 + 0x2a0) = pfVar7[0x1b];
        }
        iVar6 = *(int *)(*(int *)(iVar5 + 0x48) + 0x50);
        if (iVar6 != 0) {
          *(undefined1 *)(iVar6 + 0xf9) = *(undefined1 *)(pfVar7 + 0x2c);
        }
        if ((*(uint *)(unaff_EBP + -0x18) & 0x1000) != 0) {
          (**(code **)(*(int *)(iVar14 + 0x19c) + 0xa8))(pfVar7[0x20]);
        }
        FUN_00732086();
      }
      FUN_006a8c62(*(undefined1 *)((int)pfVar7 + 0x89));
      *(undefined1 *)(iVar14 + 0x35c) = *(undefined1 *)((int)pfVar7 + 0x8a);
      if ((*(byte *)(unaff_EBP + -0x18) & 0x80) != 0) {
        func_0x007320d8();
        *(undefined4 *)(unaff_EBP + 8) = 0;
        iVar14 = *(int *)(unaff_EBP + 0xc);
        *(undefined4 *)(unaff_EBP + -4) = 0x12;
        do {
          iVar6 = *(int *)(unaff_EBP + 8);
          *(undefined1 *)(iVar6 + 0x439 + iVar14) = *(undefined1 *)(iVar6 + 0x8b + (int)pfVar7);
          *(float *)(unaff_EBP + -0x24) = pfVar7[iVar6 + 0x1c];
          piVar9 = (int *)FUN_00465d6f();
          *(int **)(unaff_EBP + 0x18) = piVar9;
          if (*(int *)(unaff_EBP + -0x24) == -1) {
            if (((*(int *)(unaff_EBP + 0x18) != 0) &&
                (iVar6 = (**(code **)(**(int **)(unaff_EBP + 0x18) + 0x7c))
                                   (*(undefined4 *)(unaff_EBP + 8)), iVar6 != 0)) &&
               (*(int *)(unaff_EBP + 8) == 0)) {
              uVar19 = 0;
              uVar18 = 0;
LAB_00734dbb:
              (**(code **)(**(int **)(unaff_EBP + 0x18) + 0x80))(uVar18,uVar19);
            }
          }
          else {
            iVar12 = (**(code **)(*piVar9 + 0x74))(*(undefined4 *)(unaff_EBP + 8));
            iVar6 = *(int *)(iVar12 + 4);
            *(int *)(unaff_EBP + -0x1c) = iVar12;
            *(int *)(unaff_EBP + 0x10) = iVar6;
            while (iVar6 != *(int *)(iVar12 + 8)) {
              piVar9 = (int *)FUN_004753e9();
              uVar19 = (**(code **)(*piVar9 + 0x30))();
              *(undefined4 *)(unaff_EBP + -0x20) = uVar19;
              iVar6 = FUN_0050e7ad();
              if (iVar6 != 0) {
                piVar9 = (int *)FUN_0050e7ad();
                uVar19 = (**(code **)(*piVar9 + 0x1e4))();
                *(undefined4 *)(unaff_EBP + -0x20) = uVar19;
              }
              if (*(int *)(unaff_EBP + -0x20) == *(int *)(unaff_EBP + -0x24)) {
                if ((0 < *(int *)(unaff_EBP + 8)) ||
                   (iVar6 = (**(code **)(**(int **)(unaff_EBP + 0x18) + 0x7c))
                                      (*(undefined4 *)(unaff_EBP + 8)),
                   iVar6 != **(int **)(unaff_EBP + 0x10))) {
                  uVar19 = *(undefined4 *)(unaff_EBP + 8);
                  uVar18 = **(undefined4 **)(unaff_EBP + 0x10);
                  goto LAB_00734dbb;
                }
                break;
              }
              *(int *)(unaff_EBP + 0x10) = *(int *)(unaff_EBP + 0x10) + 4;
              iVar12 = *(int *)(unaff_EBP + -0x1c);
              iVar6 = *(int *)(unaff_EBP + 0x10);
            }
          }
          *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 1;
        } while (*(int *)(unaff_EBP + 8) < 3);
        *(undefined4 *)(unaff_EBP + 0x10) = 0;
        *(int *)(unaff_EBP + 8) = iVar14 + 0x24c;
        *(float **)(unaff_EBP + 0x18) = pfVar7 + 0x1c;
        do {
          (**(code **)(*(int *)(iVar14 + 0x19c) + 0x50))
                    (**(undefined1 **)(unaff_EBP + 0x18),*(undefined4 *)(unaff_EBP + 0x10));
          cVar4 = *(char *)(*(int *)(unaff_EBP + 0x10) + 0x8b + (int)pfVar7);
          *(char *)(*(int *)(unaff_EBP + 0x10) + 0x439 + iVar14) = cVar4;
          if (**(int **)(unaff_EBP + 8) != -1) {
            if (cVar4 == '\0') {
              (**(code **)(*(int *)(iVar14 + 0x198) + 0x14))(**(int **)(unaff_EBP + 8));
              piVar9 = (int *)FUN_004753e9();
              (**(code **)(*piVar9 + 0x28))();
              **(undefined4 **)(unaff_EBP + 8) = **(undefined4 **)(unaff_EBP + 0x18);
            }
            else {
              (**(code **)(*(int *)(iVar14 + 0x198) + 0x14))();
              piVar9 = (int *)FUN_004753e9();
              (**(code **)(*piVar9 + 0x2c))();
              **(undefined4 **)(unaff_EBP + 8) = 0xffffffff;
            }
          }
          *(int *)(unaff_EBP + 0x10) = *(int *)(unaff_EBP + 0x10) + 1;
          *(int *)(unaff_EBP + 0x18) = *(int *)(unaff_EBP + 0x18) + 4;
          *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 4;
        } while (*(int *)(unaff_EBP + 0x10) < 3);
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        FUN_00732f06();
        iVar14 = *(int *)(unaff_EBP + 0xc);
      }
      if ((*(uint *)(unaff_EBP + -0x18) & 0x400) != 0) {
        *(undefined4 *)(iVar14 + 0x2c4) = **(undefined4 **)(unaff_EBP + -0x34);
      }
      *(undefined4 *)(unaff_EBP + 0x10) = 0;
      *(undefined4 *)(unaff_EBP + 8) = *(undefined4 *)(unaff_EBP + -0x38);
      do {
        piVar9 = (int *)(**(code **)(**(int **)(iVar5 + 0x48) + 0xc))(_DAT_00e9982c);
        (**(code **)(*piVar9 + 0x7c))(*(undefined4 *)(unaff_EBP + 0x10));
        piVar9 = (int *)FUN_0050e7ad();
        if ((piVar9 != (int *)0x0) &&
           (((*(int *)(iVar5 + 0x48) == 0 ||
             (piVar13 = (int *)(**(code **)(*(int *)(*(int *)(iVar5 + 0x48) + 0x194) + 0x10))(),
             piVar13 == (int *)0x0)) || (cVar4 = (**(code **)(*piVar13 + 0x68))(), cVar4 != '\0'))))
        {
          (**(code **)(*piVar9 + 0x68))(*(undefined4 *)(*(int *)(unaff_EBP + 8) + -0xc));
          (**(code **)(*piVar9 + 0x6c))(**(undefined4 **)(unaff_EBP + 8));
        }
        *(int *)(unaff_EBP + 0x10) = *(int *)(unaff_EBP + 0x10) + 1;
        *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 4;
      } while (*(int *)(unaff_EBP + 0x10) < 3);
      if ((*(uint *)(unaff_EBP + -0x18) & 0x2000) != 0) {
        (**(code **)(*(int *)(iVar14 + 0x194) + 0x17c))(**(undefined4 **)(unaff_EBP + -0x40));
      }
      *(undefined1 *)(iVar14 + 0x3d1) = 0;
      goto LAB_00735bf2;
    }
    goto LAB_00734563;
  }
  if (1 < *puVar1) {
    fVar16 = (float10)(**(code **)(*_DAT_011df2c0 + 0x14))();
    *(double *)(extraout_ECX + 0x60) = (double)fVar16;
    iVar5 = FUN_008ae646();
    *(int *)(extraout_ECX + 0x6c) = iVar5;
    iVar14 = *(int *)(_DAT_011dc64c + 0x58);
    *puVar1 = 0;
    *(int *)(extraout_ECX + 0x6c) = iVar5 + iVar14;
  }
  piVar9 = *(int **)(*(int *)(extraout_ECX + 0x48) + 0x44);
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  *(int **)(unaff_EBP + -0x40) = piVar9;
  uVar3 = FUN_0064dd45(*(undefined4 *)(unaff_EBP + 0x10));
  uVar19 = *(undefined4 *)(extraout_ECX + 0x3c);
  *(undefined1 *)(unaff_EBP + 0x10) = uVar3;
  pfVar7 = (float *)func_0x0073201a(uVar19);
  iVar14 = extraout_ECX;
  if (*(int *)(extraout_ECX + 0x38) != *(int *)(extraout_ECX + 0x3c)) {
    pfVar8 = (float *)FUN_00731ffb(*(int *)(extraout_ECX + 0x38));
    pfVar15 = pfVar7;
    for (iVar14 = 0x30; iVar14 != 0; iVar14 = iVar14 + -1) {
      *pfVar15 = *pfVar8;
      pfVar8 = pfVar8 + 1;
      pfVar15 = pfVar15 + 1;
    }
    piVar9 = *(int **)(unaff_EBP + -0x40);
    iVar14 = *(int *)(unaff_EBP + -0x1c);
  }
  iVar5 = *(int *)(unaff_EBP + 8);
  *pfVar7 = *(float *)(unaff_EBP + 0xc);
  if (*(int *)(iVar5 + 0x38) == 1) {
    uVar19 = *(undefined4 *)(iVar5 + 0x10);
  }
  else {
    uVar19 = *(undefined4 *)(iVar5 + 0x14);
  }
  *(undefined4 *)(iVar14 + 0x34) = uVar19;
  FUN_008139bb(unaff_EBP + -0x14,0x17);
  iVar14 = *(int *)(unaff_EBP + 8);
  if (*(char *)(iVar14 + 0x20) != '\0') {
    *(undefined4 *)(iVar14 + 0x24) = 0;
    *(undefined1 *)(iVar14 + 0x20) = 0;
    return;
  }
  *(int *)(unaff_EBP + -0x3c) = unaff_EBP + -0x14;
  *(undefined4 *)(unaff_EBP + -0x38) = *(undefined4 *)(unaff_EBP + 8);
  if ((*(byte *)(unaff_EBP + -0x14) & 0x40) != 0) {
    pfVar8 = pfVar7 + 0x17;
    func_0x00731dd6(0x40,pfVar8,8);
    func_0x00731dd6(0x40,pfVar7 + 0x19,1);
    if (piVar9 != (int *)0x0) {
      (**(code **)(*piVar9 + 0x13c))(pfVar7[0x19]);
      iVar14 = *piVar9;
      *(int *)(unaff_EBP + -0x40) = iVar14;
      fVar16 = (float10)(**(code **)(iVar14 + 0xa8))();
      fVar17 = (float10)(int)*pfVar8;
      if ((int)*pfVar8 < 0) {
        fVar17 = fVar17 + (float10)_DAT_00d26090;
      }
      *(float *)(unaff_EBP + 0xc) = (float)((fVar17 / (float10)_DAT_00df3590) * fVar16);
      (**(code **)(*(int *)(unaff_EBP + -0x40) + 0x38))(*(undefined4 *)(unaff_EBP + 0xc));
    }
  }
  if ((*(byte *)(unaff_EBP + -0x14) & 0x80) != 0) {
    func_0x00731dd6(0x80,pfVar7 + 0x18,4);
    if (piVar9 != (int *)0x0) {
      (**(code **)(*piVar9 + 0x178))(pfVar7[0x18]);
    }
  }
  iVar5 = *(int *)(*(int *)(unaff_EBP + -0x1c) + 0x48);
  *(int *)(unaff_EBP + -0x18) = iVar5;
  if ((*(uint *)(unaff_EBP + -0x14) & 0x200000) != 0) {
    func_0x00735e8d(0x200000,pfVar7 + 0x2e,5,_DAT_00d2b0b0);
  }
  if ((*(uint *)(unaff_EBP + -0x14) & 0x400000) != 0) {
    iVar14 = FUN_0058ece1(1);
    cVar4 = '\x01' - (iVar14 != 1);
    *(char *)(unaff_EBP + 0xc) = cVar4;
    *(char *)(pfVar7 + 0x2f) = cVar4;
    if (iVar5 != 0) {
      (**(code **)(*(int *)(iVar5 + 0x194) + 0x14c))(*(undefined4 *)(unaff_EBP + 0xc));
    }
    piVar9 = (int *)(**(code **)(*(int *)(iVar5 + 0x194) + 0x10))();
    if (piVar9 != (int *)0x0) {
      uVar19 = (**(code **)(*piVar9 + 0x54))();
      *(undefined4 *)(unaff_EBP + 0xc) = uVar19;
      iVar14 = (**(code **)(*piVar9 + 0xc4))();
      if ((iVar14 != *(int *)(unaff_EBP + 0xc)) &&
         (piVar9 = (int *)FUN_00465d6f(), piVar9 != (int *)0x0)) {
        (**(code **)(*piVar9 + 0x14c))(*(undefined1 *)(pfVar7 + 0x2f));
      }
    }
  }
  func_0x00731dfb(0x20,pfVar7 + 0x15,0,6);
  func_0x00731dfb(0x20,pfVar7 + 0x16,0,6);
  if ((*(uint *)(unaff_EBP + -0x14) & 0x10000) == 0) {
    *(undefined4 *)(unaff_EBP + -0x4c) = 0;
    *(undefined4 *)(unaff_EBP + -0x48) = 0;
    *(undefined4 *)(unaff_EBP + -0x44) = 0;
    iVar14 = FUN_0058ece1(1);
    pfVar8 = pfVar7 + 2;
    if (iVar14 == 1) {
      FUN_00735de8(1,pfVar8,_DAT_00e18ce0);
      fVar16 = (float10)(**(code **)(*_DAT_011d8368 + 0x80))
                                  (*pfVar8,pfVar7[4],unaff_EBP + -0x4c,unaff_EBP + 0xf);
      *(float *)(unaff_EBP + -0x40) = (float)fVar16;
      pfVar7[3] = *(float *)(unaff_EBP + -0x40) + (float)_DAT_00d2b090;
    }
    else {
      FUN_00735db3(1,pfVar8,_DAT_00e18ce0);
    }
    (**(code **)(*_DAT_011d8368 + 0x80))(*pfVar8,pfVar7[4],unaff_EBP + -0x4c,unaff_EBP + 0xf);
    if (_DAT_00e5f3b4 == *(int *)(unaff_EBP + 0x18)) {
      if (_DAT_011d39dc == 0x14) {
        _DAT_011d39dc = 0;
      }
      _DAT_011d39dc = _DAT_011d39dc + 1;
      iVar14 = FUN_0058ece1(1);
      if (iVar14 == 1) {
        FUN_00735e55(0x100,pfVar7 + 5,0x11d39ec,_DAT_00e18ce0);
        pfVar7[6] = 0.0;
      }
      else {
        FUN_00735e1d(0x100,pfVar7 + 5,0x11d39ec,_DAT_00e18ce0);
      }
      FUN_00735e1d(0x200,pfVar7 + 8,0x11d39ec,_DAT_00e18cdc);
      FUN_00735e1d(0x400,pfVar7 + 0xb,0x11d39ec,_DAT_00e18cdc);
      pfVar8 = pfVar7 + 0xe;
      uVar18 = 0x80000;
      uVar19 = _DAT_00e18ce0;
LAB_007352dc:
      FUN_00735e1d(uVar18,pfVar8,0x11d39ec,uVar19);
    }
    else {
      iVar14 = FUN_0058ece1(1);
      pfVar8 = pfVar7 + 5;
      uVar18 = 0x100;
      uVar19 = _DAT_00e1a23c;
      if (iVar14 != 1) goto LAB_007352dc;
      FUN_00735e55(0x100,pfVar8,0x11d39ec,_DAT_00e1a23c);
      pfVar7[6] = 0.0;
    }
    if (*(int *)(unaff_EBP + 0x18) == _DAT_00e5f3b4) {
      uVar19 = FUN_0058ecfc(0xc,0x20);
      FUN_00736026(2,pfVar7 + 0x11,uVar19,_DAT_00dcadf8);
      FUN_00736026(4,pfVar7 + 0x12,uVar19,_DAT_00d4a2d0);
      FUN_00736026(8,pfVar7 + 0x13,uVar19,_DAT_00dcae18);
      uVar18 = _DAT_00dcae18;
    }
    else {
      uVar19 = 0xc;
      FUN_00736026(2,pfVar7 + 0x11,0xc,_DAT_00dcadf8);
      FUN_00736026(4,pfVar7 + 0x12,0xc,_DAT_00d4a2d0);
      FUN_00736026(8,pfVar7 + 0x13,0xc,_DAT_00dcae18);
      uVar18 = _DAT_00d4a2d0;
    }
    FUN_00736026(0x10,pfVar7 + 0x14,uVar19,uVar18);
    *(undefined4 *)(unaff_EBP + -0x20) = 0;
    pfVar8 = pfVar7 + 0x27;
    do {
      fVar11 = (float)FUN_0058ecfc(0,3);
      pfVar8[-3] = fVar11;
      fVar11 = (float)FUN_0058ecfc(0,1);
      *pfVar8 = fVar11;
      iVar12 = FUN_0058ece1(1);
      iVar14 = *(int *)(unaff_EBP + -0x20);
      *(int *)(unaff_EBP + -0x20) = *(int *)(unaff_EBP + -0x20) + 1;
      pfVar8 = pfVar8 + 1;
      iVar6 = *(int *)(unaff_EBP + -0x20);
      *(char *)((int)pfVar7 + iVar14 + 0x8b) = '\x01' - (iVar12 != 1);
    } while (iVar6 < 3);
    iVar14 = FUN_0058ece1(1);
    *(char *)((int)pfVar7 + 0x89) = '\x01' - (iVar14 != 1);
    iVar14 = FUN_0058ece1(1);
    uVar19 = _DAT_00d6fb54;
    *(char *)((int)pfVar7 + 0x8a) = '\x01' - (iVar14 != 1);
    FUN_00736026(0x800,pfVar7 + 0x1a,10,uVar19);
    FUN_00736026(0x1000,pfVar7 + 0x1b,10,_DAT_00d6fb54);
    iVar14 = FUN_0058ece1(1);
    *(char *)(pfVar7 + 0x2c) = '\x01' - (iVar14 != 1);
    if (*(int *)(unaff_EBP + 0x18) == _DAT_00e5f3b4) {
      func_0x00735e8d(0x8000,pfVar7 + 0x21,7,0x3f800000);
      func_0x00731e5a(0x8000,pfVar7 + 0x22);
    }
    else {
      func_0x00735e8d(0x8000,pfVar7 + 0x21,5,0x3f800000);
    }
    pfVar8 = pfVar7 + 0x1c;
    *(undefined4 *)(unaff_EBP + -0x24) = 3;
    do {
      uVar18 = 1;
      uVar19 = (**(code **)(*(int *)(*(int *)(*(int *)(*(int *)(unaff_EBP + -0x1c) + 0x48) + 0x24) +
                                    0x2a4) + 0x10))(1);
      FUN_00731e24(0x2000,pfVar8,0xffffffff,uVar19,uVar18);
      pfVar8 = pfVar8 + 1;
      piVar9 = (int *)(unaff_EBP + -0x24);
      *piVar9 = *piVar9 + -1;
    } while (*piVar9 != 0);
    func_0x00731dd6(0x4000,pfVar7 + 0x1f,2);
    if (*(int *)(unaff_EBP + 0x18) == _DAT_00e5f3b4) {
      FUN_00736026(0x40000,pfVar7 + 0x20,7,0x3f800000);
    }
    cVar4 = func_0x00731dfb(0x20000,pfVar7 + 0x2a,0,0xff);
    if ((cVar4 != '\0') && (pfVar7[0x2a] != 0.0)) {
      fVar16 = (float10)FUN_00593e00(0xc);
      pfVar7[0x2b] = (float)fVar16;
    }
    func_0x00731dfb(0x100000,pfVar7 + 0x2d,0,0xf);
    iVar14 = *(int *)(unaff_EBP + 8);
  }
  else {
    iVar14 = *(int *)(unaff_EBP + 8);
    if (*(int *)(iVar5 + 0x2cc) == 0) {
      func_0x0087c1d2();
    }
    else {
      FUN_0087eae8(iVar14);
    }
  }
  if (*(int *)(iVar14 + 0x38) == 1) {
    iVar6 = *(int *)(iVar14 + 0x10);
  }
  else {
    iVar6 = *(int *)(iVar14 + 0x14);
  }
  iVar12 = *(int *)(unaff_EBP + -0x1c);
  _DAT_011d3a18 = _DAT_011d3a18 + (iVar6 - *(int *)(iVar12 + 0x34));
  if (*(char *)(iVar14 + 0x20) == '\0') {
    if ((*(uint *)(unaff_EBP + -0x14) & 0x10000) != 0) {
      return;
    }
    fVar11 = (float)(**(code **)(*(int *)(*(int *)(iVar12 + 0x48) + 0x19c) + 0x8c))();
    if (pfVar7[0x2a] != fVar11) {
      if ((fVar11 != 0.0) && (iVar14 = FUN_004f5213(), iVar14 != 0)) {
        if (*(int *)(iVar12 + 0x48) == 0) {
          iVar14 = 0;
        }
        else {
          iVar14 = *(int *)(iVar12 + 0x48) + 0x19c;
        }
        FUN_006c6364(iVar14);
      }
      uVar19 = FUN_00851232();
      FUN_00473d18(uVar19);
      FUN_004128d2(pfVar7 + 2);
      func_0x00732099(*(undefined4 *)(unaff_EBP + 0x10));
      if ((pfVar7[0x2a] != 0.0) && (iVar14 = FUN_004f5213(), iVar14 != 0)) {
        if (*(int *)(iVar12 + 0x48) == 0) {
          iVar14 = 0;
        }
        else {
          iVar14 = *(int *)(iVar12 + 0x48) + 0x19c;
        }
        FUN_006c7d76(iVar14);
      }
    }
    cVar4 = *(char *)(unaff_EBP + 0x10);
    iVar14 = *(int *)(unaff_EBP + -0x1c);
    *(undefined1 *)(iVar5 + 0x3d1) = 1;
    piVar9 = *(int **)(*(int *)(iVar14 + 0x48) + 0x4c);
    if (cVar4 != '\0') {
      iVar14 = (**(code **)(*(int *)(iVar5 + 0x19c) + 0x8c))();
      if (iVar14 != 0) {
        fVar11 = pfVar7[0x2b];
        iVar14 = iVar5 + 0x19c;
        FUN_004f5213(iVar14,fVar11);
        FUN_006c7218(iVar14,fVar11);
      }
      if ((*(int *)(*(int *)(*(int *)(unaff_EBP + -0x1c) + 0x48) + 0x34) == 0) &&
         (*(int *)(iVar5 + 0x2cc) == 0)) {
        uVar19 = FUN_00851232();
        FUN_00473d18(uVar19);
        FUN_004128d2(pfVar7 + 2);
        func_0x00732099(1);
      }
      if ((*(byte *)(unaff_EBP + -0x14) & 2) != 0) {
        *(float *)(iVar5 + 0x29c) = pfVar7[0x11];
      }
      if ((*(byte *)(unaff_EBP + -0x14) & 4) != 0) {
        *(float *)(iVar5 + 0x2b8) = pfVar7[0x12];
      }
      if ((*(byte *)(unaff_EBP + -0x14) & 8) != 0) {
        *(float *)(iVar5 + 0x2c0) = pfVar7[0x13];
      }
      if ((*(byte *)(unaff_EBP + -0x14) & 0x10) != 0) {
        *(float *)(iVar5 + 0x2b0) = pfVar7[0x14];
      }
      if ((*(byte *)(unaff_EBP + -0x14) & 0x20) != 0) {
        *(float *)(iVar5 + 0x2a8) = pfVar7[0x15];
        *(float *)(iVar5 + 0x2ac) = pfVar7[0x16];
      }
      if (piVar9 != (int *)0x0) {
        cVar4 = (**(code **)(*piVar9 + 0x164))();
        if (cVar4 != '\0') {
          uVar2 = *(uint *)(*(int *)(unaff_EBP + -0x1c) + 0x28);
          *(undefined4 *)(unaff_EBP + 0x10) = 0;
          if (((1 < uVar2) &&
              (pfVar8 = (float *)FUN_00731ffb(*(int *)(*(int *)(unaff_EBP + -0x1c) + 0x3c) - 1U & 3)
              , pfVar8 != (float *)0x0)) &&
             (*(float *)(unaff_EBP + 8) = *pfVar7 - *pfVar8,
             extraout_ST0_00 < (float10)*(float *)(unaff_EBP + 8))) {
            *(float *)(unaff_EBP + 8) = *(float *)(unaff_EBP + 8) / (float)_DAT_00d2b180;
            *(float *)(unaff_EBP + 0x10) = (pfVar7[0x11] - pfVar8[0x11]) / *(float *)(unaff_EBP + 8)
            ;
          }
          (**(code **)(*piVar9 + 0x5c))(pfVar7 + 5);
          iVar14 = *piVar9;
          *(undefined4 *)(unaff_EBP + -0x4c) = 0;
          *(undefined4 *)(unaff_EBP + -0x48) = *(undefined4 *)(unaff_EBP + 0x10);
          *(undefined4 *)(unaff_EBP + -0x44) = 0;
          (**(code **)(iVar14 + 0x6c))(unaff_EBP + -0x4c);
        }
        if ((*(uint *)(unaff_EBP + -0x14) & 0x200) != 0) {
          (**(code **)(*piVar9 + 0x78))(pfVar7 + 8);
        }
        if ((*(uint *)(unaff_EBP + -0x14) & 0x400) != 0) {
          (**(code **)(*piVar9 + 0x8c))(pfVar7 + 0xb);
        }
        if ((*(uint *)(unaff_EBP + -0x14) & 0x80000) != 0) {
          (**(code **)(*piVar9 + 200))(pfVar7 + 0xe);
        }
        iVar14 = *piVar9;
        *(undefined4 *)(unaff_EBP + -0x4c) = 0;
        *(undefined4 *)(unaff_EBP + -0x48) = 0;
        *(undefined4 *)(unaff_EBP + -0x44) = 0;
        (**(code **)(iVar14 + 0x94))(unaff_EBP + -0x4c);
        iVar14 = *piVar9;
        *(undefined4 *)(unaff_EBP + -0x4c) = 0;
        *(undefined4 *)(unaff_EBP + -0x48) = 0;
        *(undefined4 *)(unaff_EBP + -0x44) = 0;
        (**(code **)(iVar14 + 0x6c))(unaff_EBP + -0x4c);
        iVar14 = *piVar9;
        *(undefined4 *)(unaff_EBP + -0x4c) = 0;
        *(undefined4 *)(unaff_EBP + -0x48) = 0;
        *(undefined4 *)(unaff_EBP + -0x44) = 0;
        (**(code **)(iVar14 + 0x84))(unaff_EBP + -0x4c);
      }
      if ((*(uint *)(unaff_EBP + -0x14) & 0x800) != 0) {
        *(float *)(iVar5 + 0x2a4) = pfVar7[0x1a];
      }
      if ((*(uint *)(unaff_EBP + -0x14) & 0x1000) != 0) {
        *(float *)(iVar5 + 0x2a0) = pfVar7[0x1b];
      }
      iVar14 = *(int *)(*(int *)(*(int *)(unaff_EBP + -0x1c) + 0x48) + 0x50);
      if (iVar14 != 0) {
        *(undefined1 *)(iVar14 + 0xf9) = *(undefined1 *)(pfVar7 + 0x2c);
      }
      piVar9 = (int *)(**(code **)(**(int **)(*(int *)(unaff_EBP + -0x1c) + 0x48) + 0xc))
                                (_DAT_00e9982c);
      if (piVar9 != (int *)0x0) {
        fVar16 = (float10)(**(code **)(*piVar9 + 0x128))();
        if ((fVar16 <= (float10)pfVar7[0x21]) ||
           (fVar16 = (float10)(**(code **)(*piVar9 + 0x128))(),
           (float10)pfVar7[0x21] < fVar16 * (float10)_DAT_00e1a240)) {
          (**(code **)(*piVar9 + 300))(pfVar7[0x21]);
        }
        if (*(int *)(unaff_EBP + 0x18) == _DAT_00e5f3b4) {
          (**(code **)(*piVar9 + 0x124))(*(undefined1 *)(pfVar7 + 0x22));
        }
      }
      if ((*(uint *)(unaff_EBP + -0x14) & 0x40000) != 0) {
        (**(code **)(*(int *)(iVar5 + 0x19c) + 0xa8))(pfVar7[0x20]);
      }
      FUN_00732086();
    }
    FUN_006a8c62(*(undefined1 *)((int)pfVar7 + 0x89));
    *(undefined1 *)(iVar5 + 0x35c) = *(undefined1 *)((int)pfVar7 + 0x8a);
    if ((*(uint *)(unaff_EBP + -0x14) & 0x2000) != 0) {
      func_0x007320f2();
      *(undefined4 *)(unaff_EBP + -4) = 0x28;
      iVar14 = 0;
      do {
        *(undefined1 *)(iVar14 + 0x439 + iVar5) = *(undefined1 *)((int)pfVar7 + iVar14 + 0x8b);
        *(float *)(unaff_EBP + 0x10) = pfVar7[iVar14 + 0x1c];
        piVar9 = (int *)FUN_00465d6f();
        *(int **)(unaff_EBP + 8) = piVar9;
        if (*(int *)(unaff_EBP + 0x10) == -1) {
          if (((*(int *)(unaff_EBP + 8) != 0) &&
              (iVar6 = (**(code **)(**(int **)(unaff_EBP + 8) + 0x7c))(iVar14), iVar6 != 0)) &&
             (iVar14 == 0)) {
            (**(code **)(**(int **)(unaff_EBP + 8) + 0x80))(0,0);
          }
        }
        else {
          iVar5 = (**(code **)(*piVar9 + 0x74))(iVar14);
          piVar9 = *(int **)(iVar5 + 4);
          *(int *)(unaff_EBP + 0xc) = iVar5;
          for (; piVar9 != *(int **)(iVar5 + 8); piVar9 = piVar9 + 1) {
            piVar13 = (int *)FUN_004753e9();
            uVar19 = (**(code **)(*piVar13 + 0x30))();
            *(undefined4 *)(unaff_EBP + 0x18) = uVar19;
            iVar5 = FUN_0050e7ad();
            if (iVar5 != 0) {
              piVar13 = (int *)FUN_0050e7ad();
              uVar19 = (**(code **)(*piVar13 + 0x1e4))();
              *(undefined4 *)(unaff_EBP + 0x18) = uVar19;
            }
            if (*(int *)(unaff_EBP + 0x18) == *(int *)(unaff_EBP + 0x10)) {
              iVar5 = *piVar9;
              iVar6 = (**(code **)(**(int **)(unaff_EBP + 8) + 0x7c))(iVar14);
              if (iVar6 != iVar5) {
                (**(code **)(**(int **)(unaff_EBP + 8) + 0x80))(iVar5,iVar14);
              }
              break;
            }
            iVar5 = *(int *)(unaff_EBP + 0xc);
          }
          iVar5 = *(int *)(unaff_EBP + -0x18);
        }
        iVar14 = iVar14 + 1;
      } while (iVar14 < 3);
      *(int *)(unaff_EBP + 0x10) = iVar5 + 0x24c;
      iVar14 = 0;
      *(float **)(unaff_EBP + 8) = pfVar7 + 0x1c;
      do {
        (**(code **)(*(int *)(iVar5 + 0x19c) + 0x50))(**(undefined1 **)(unaff_EBP + 8),iVar14);
        cVar4 = *(char *)((int)pfVar7 + iVar14 + 0x8b);
        piVar9 = *(int **)(unaff_EBP + 0x10);
        *(char *)(iVar14 + 0x439 + iVar5) = cVar4;
        if (*piVar9 != -1) {
          if (cVar4 == '\0') {
            (**(code **)(*(int *)(iVar5 + 0x198) + 0x14))(*piVar9);
            piVar9 = (int *)FUN_004753e9();
            (**(code **)(*piVar9 + 0x28))();
          }
          else {
            (**(code **)(*(int *)(iVar5 + 0x198) + 0x14))();
            piVar9 = (int *)FUN_004753e9();
            (**(code **)(*piVar9 + 0x2c))();
          }
        }
        *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 4;
        *(int *)(unaff_EBP + 0x10) = *(int *)(unaff_EBP + 0x10) + 4;
        iVar14 = iVar14 + 1;
      } while (iVar14 < 3);
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      FUN_00732f2c();
    }
    if ((*(uint *)(unaff_EBP + -0x14) & 0x4000) != 0) {
      *(float *)(iVar5 + 0x2c4) = pfVar7[0x1f];
    }
    *(undefined4 *)(unaff_EBP + 0x10) = 0;
    *(float **)(unaff_EBP + 8) = pfVar7 + 0x27;
    do {
      piVar9 = (int *)(**(code **)(**(int **)(*(int *)(unaff_EBP + -0x1c) + 0x48) + 0xc))
                                (_DAT_00e9982c);
      (**(code **)(*piVar9 + 0x7c))(*(undefined4 *)(unaff_EBP + 0x10));
      piVar9 = (int *)FUN_0050e7ad();
      if ((piVar9 != (int *)0x0) &&
         (((iVar14 = *(int *)(*(int *)(unaff_EBP + -0x1c) + 0x48), iVar14 == 0 ||
           (piVar13 = (int *)(**(code **)(*(int *)(iVar14 + 0x194) + 0x10))(), piVar13 == (int *)0x0
           )) || (cVar4 = (**(code **)(*piVar13 + 0x68))(), cVar4 != '\0')))) {
        (**(code **)(*piVar9 + 0x68))(*(undefined4 *)(*(int *)(unaff_EBP + 8) + -0xc));
        (**(code **)(*piVar9 + 0x6c))(**(undefined4 **)(unaff_EBP + 8));
      }
      *(int *)(unaff_EBP + 0x10) = *(int *)(unaff_EBP + 0x10) + 1;
      *(int *)(unaff_EBP + 8) = *(int *)(unaff_EBP + 8) + 4;
    } while (*(int *)(unaff_EBP + 0x10) < 3);
    if ((*(uint *)(unaff_EBP + -0x14) & 0x100000) != 0) {
      (**(code **)(*(int *)(iVar5 + 0x194) + 0x17c))(pfVar7[0x2d]);
    }
    *(undefined1 *)(iVar5 + 0x3d1) = 0;
LAB_00735bf2:
    FUN_0091d03d();
    return;
  }
LAB_00734563:
  *(undefined4 *)(iVar14 + 0x24) = 0;
  *(undefined1 *)(iVar14 + 0x20) = 0;
  return;
}


