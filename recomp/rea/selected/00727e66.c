// 00727e66 FUN_00727e66 [[00727e66, 00728b57]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __fastcall FUN_00727e66(int param_1)

{
  float fVar1;
  float fVar2;
  char cVar3;
  int *piVar4;
  int *piVar5;
  int iVar6;
  int *piVar7;
  undefined4 uVar8;
  undefined1 *puVar9;
  float10 fVar10;
  undefined1 auStack_170 [16];
  undefined1 auStack_160 [16];
  undefined1 auStack_150 [32];
  float fStack_130;
  float fStack_12c;
  float fStack_128;
  undefined1 auStack_120 [16];
  undefined1 auStack_110 [44];
  float fStack_e4;
  float fStack_e0;
  float fStack_dc;
  float fStack_d4;
  float fStack_d0;
  float fStack_cc;
  undefined **ppuStack_c4;
  undefined4 uStack_c0;
  undefined4 uStack_bc;
  undefined1 uStack_b8;
  float fStack_b4;
  float fStack_b0;
  float fStack_ac;
  float fStack_a4;
  float fStack_a0;
  float fStack_9c;
  float fStack_94;
  float fStack_90;
  float fStack_8c;
  undefined4 auStack_74 [2];
  float fStack_6c;
  float afStack_68 [2];
  undefined4 uStack_60;
  undefined4 uStack_5c;
  int *piStack_58;
  float fStack_54;
  float fStack_50;
  float fStack_4c;
  float fStack_48;
  float fStack_44;
  float fStack_40;
  char cStack_3c;
  undefined1 uStack_3b;
  char cStack_3a;
  char cStack_39;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  undefined4 uStack_1c;
  char cStack_15;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  int *piStack_8;
  
  piVar4 = (int *)FUN_006eeef3();
  piStack_8 = (int *)0x0;
  if ((piVar4 != (int *)0x0) &&
     (piStack_8 = (int *)(**(code **)(*piVar4 + 0x54))(), piStack_8 != (int *)0x0)) {
    piVar5 = (int *)FUN_00465d6f();
    cVar3 = (**(code **)(*piVar5 + 0x16c))();
    if (cVar3 != '\0') {
      piStack_8 = (int *)(**(code **)(*piVar5 + 0x14))();
    }
  }
  cStack_15 = '\0';
  if (piVar4 != (int *)0x0) {
    piVar5 = (int *)(**(code **)(*piVar4 + 0xc4))();
    piVar5 = (int *)(**(code **)(*piVar5 + 0xc))(DAT_00e99878);
    if (piVar5 != (int *)0x0) {
      iVar6 = (**(code **)(*piVar5 + 0x40))();
      cStack_15 = '\x01' - (iVar6 != 1);
    }
  }
  if ((*(char *)(*(int *)(param_1 + -4) + 0x28c) == '\0') &&
     (*(char *)(*(int *)(param_1 + -4) + 0x28d) == '\0')) {
    if ((piStack_8 == (int *)0x0) ||
       (iVar6 = (**(code **)(*(int *)piStack_8[9] + 0x10))(), iVar6 != DAT_00e99668)) {
      if (*(char *)(*(int *)(param_1 + 0x8c) + 0x4c) == '\0') {
        iVar6 = (**(code **)(*piVar4 + 0x1e8))(0);
        if ((iVar6 == 0) || (iVar6 = FUN_004f831d(), iVar6 == 0)) goto LAB_0072896c;
        piVar4 = (int *)FUN_004f831d();
        uVar8 = (**(code **)(**(int **)(param_1 + -4) + 0x78))();
        FUN_00473d18(uVar8);
        uVar8 = (**(code **)(*piVar4 + 0x78))();
        FUN_00473d18(uVar8);
        FUN_0044e15a(&fStack_130);
        FUN_0044e15a(auStack_170);
        fStack_14 = afStack_68[0];
        fStack_c = (float)uStack_60;
        FUN_004975df();
        FUN_0044e15a(&fStack_14);
        auStack_74[0] = fStack_c;
        fStack_6c = -fStack_14;
        FUN_006cbde2(auStack_74);
        FUN_004128d2(&fStack_14);
        FUN_004128d2(afStack_68);
        FUN_004128d2(auStack_74);
        puVar9 = auStack_150;
      }
      else {
        if (*(char *)(*(int *)(param_1 + 0x8c) + 0x4d) != '\0') {
          uVar8 = (**(code **)(**(int **)(param_1 + -4) + 0x78))();
          FUN_008500ca(param_1 + 0xd0,uVar8);
          goto LAB_00728980;
        }
        if (piVar4 == (int *)0x0) goto LAB_0072896c;
        piVar5 = (int *)(**(code **)(*piVar4 + 0x1e8))(0);
        if ((piVar5 == (int *)0x0) || (iVar6 = (**(code **)(*piVar5 + 0x1c))(), iVar6 != 2))
        goto LAB_007287fb;
        puVar9 = (undefined1 *)(**(code **)(*piVar5 + 0x10))(0);
      }
      goto LAB_00728974;
    }
    piVar5 = (int *)FUN_00465d6f();
    if (piVar5 == (int *)0x0) {
LAB_007287fb:
      (**(code **)(*piVar4 + 0x1e8))(0);
      piVar4 = (int *)FUN_004f831d();
      puVar9 = (undefined1 *)(**(code **)(*piVar4 + 0x78))();
      goto LAB_00728974;
    }
    (**(code **)(*piVar5 + 0x4c))();
    piStack_58 = (int *)FUN_004f831d();
    if (piStack_58 != (int *)0x0) {
      piVar7 = (int *)(**(code **)(*piVar4 + 0x1e8))(0);
      piVar5 = piStack_58;
      if ((piVar7 == (int *)0x0) ||
         (((iVar6 = (**(code **)(*piVar7 + 0x1c))(), iVar6 == 3 &&
           (cVar3 = (**(code **)(*piVar4 + 0x47c))(), piVar5 = piStack_8, cVar3 != '\0')) ||
          (iVar6 = (**(code **)(*piVar7 + 0x1c))(), piVar5 = piStack_58, iVar6 != 3))))
      goto LAB_0072896f;
      piVar4 = (int *)(**(code **)(*piVar4 + 0x54))();
      cStack_3a = piStack_8 != piVar4;
      (**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x1fc))();
      piVar4 = (int *)FUN_007276ec();
      fStack_38 = _DAT_00d2b0b0;
      if (piVar4 != (int *)0x0) {
        piVar5 = (int *)(**(code **)(*piVar4 + 0x10))();
        if (*piVar5 == 0) {
          iVar6 = (**(code **)(*piVar4 + 0x10))();
          fStack_38 = *(float *)(iVar6 + 4);
        }
        else {
          piVar5 = (int *)(**(code **)(*piVar4 + 0x10))();
          if (*piVar5 == 1) {
            iVar6 = (**(code **)(*piVar4 + 0x10))();
            fStack_38 = *(float *)(iVar6 + 8);
          }
        }
      }
      fVar10 = (float10)(**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x1f8))();
      fStack_38 = (float)(fVar10 * (float10)fStack_38);
      fVar10 = (float10)FUN_004873c3(_DAT_00d6fb54,fStack_38);
      fStack_38 = (float)fVar10;
      uVar8 = (**(code **)(*piVar7 + 0x10))(0);
      FUN_00473d18(uVar8);
      uStack_1c = 0;
      uVar8 = FUN_0084f4ff();
      FUN_0044e15a(uVar8);
      uVar8 = FUN_0084f4ff();
      FUN_0044e15a(uVar8);
      piVar4 = piStack_8;
      uStack_c0 = FUN_0091cb47();
      piStack_58 = (int *)0x0;
      uStack_5c = 0;
      fStack_14 = fStack_e4 * fStack_38;
      fStack_10 = fStack_e0 * fStack_38;
      fStack_c = fStack_dc * fStack_38;
      ppuStack_c4 = &PTR_FUN_00dfbe74;
      uStack_bc = 0x100;
      uStack_b8 = 0;
      fStack_34 = fStack_14 + fStack_d4;
      uStack_3b = 0;
      fStack_30 = fStack_10 + fStack_d0;
      fStack_2c = fStack_c + fStack_cc;
      cStack_3c = (**(code **)(*DAT_011d8368 + 0x8c))
                            (&fStack_d4,&fStack_34,&fStack_54,&piStack_58,auStack_74,&uStack_3b,1);
      if (cStack_3c != '\0') {
        fStack_34 = fStack_54 - fStack_d4;
        fStack_30 = fStack_50 - fStack_d0;
        fStack_2c = fStack_4c - fStack_cc;
        FUN_0048f7f6();
        fVar10 = (float10)_CIsqrt();
        piStack_8 = (int *)(float)fVar10;
        fVar10 = (float10)FUN_0050104d(fStack_38,piStack_8);
        fStack_38 = (float)fVar10;
      }
      fStack_34 = fStack_e4 * fStack_38;
      fStack_30 = fStack_e0 * fStack_38;
      fStack_2c = fStack_dc * fStack_38;
      cStack_39 = (**(code **)(*DAT_011fd0ac + 0x70))
                            (&uStack_1c,&fStack_54,auStack_74,&uStack_5c,&fStack_d4,&fStack_34,
                             &ppuStack_c4,1,0,0,1,0);
      FUN_0044e15a(&fStack_54);
      if ((cStack_3c == '\0') && (cStack_39 == '\0')) {
        fStack_14 = fStack_e4 * fStack_38;
        fStack_10 = fStack_e0 * fStack_38;
        fStack_c = fStack_dc * fStack_38;
        fStack_34 = fStack_14 + fStack_d4;
        fStack_30 = fStack_10 + fStack_d0;
        fStack_2c = fStack_c + fStack_cc;
        FUN_004128d2(&fStack_34);
      }
      uVar8 = (**(code **)(**(int **)(param_1 + -4) + 0x78))();
      FUN_00473d18(uVar8);
      uVar8 = (**(code **)(*piVar4 + 0x78))();
      FUN_00473d18(uVar8);
      FUN_0044e15a(auStack_160);
      if (cStack_15 == '\0') {
        if (cStack_3a != '\0') {
          uVar8 = (**(code **)(*piVar4 + 0x60))();
          FUN_004128d2(uVar8);
          iVar6 = *(int *)(param_1 + 0x8c);
          fVar2 = *(float *)(iVar6 + 0x6c);
          fVar1 = *(float *)(iVar6 + 0x68);
          fStack_24 = fVar1 * fStack_a0 + fVar2 * fStack_90 + fStack_24;
          fStack_20 = fVar1 * fStack_9c + fVar2 * fStack_8c + fStack_20;
          piStack_8 = *(int **)(iVar6 + 100);
          fStack_14 = (float)piStack_8 * fStack_b4;
          fStack_10 = (float)piStack_8 * fStack_b0;
          fStack_c = (float)piStack_8 * fStack_ac;
          fStack_28 = fVar1 * fStack_a4 + fVar2 * fStack_94 + fStack_28 + fStack_14;
          goto LAB_00728551;
        }
        fStack_10 = (float)_DAT_00d51230;
        fStack_34 = fStack_10 * 0.0;
        piStack_8 = *(int **)(*(int *)(param_1 + 0x8c) + 0x74);
        fStack_38 = (float)piStack_8 * 0.0;
        fStack_48 = fStack_38 + fStack_34;
        fStack_44 = (float)piStack_8 + fStack_10;
        fStack_40 = fStack_38 + fStack_34;
        fStack_14 = fStack_28 - fStack_34;
        fStack_10 = fStack_24 - fStack_10;
        fStack_c = fStack_20 - fStack_34;
        fStack_2c = fStack_34;
        cStack_39 = (**(code **)(*DAT_011fd0ac + 0x70))
                              (&uStack_1c,&fStack_54,auStack_74,&uStack_5c,&fStack_14,&fStack_48,
                               &ppuStack_c4,1,0,0,1,0);
        cVar3 = (**(code **)(*piVar7 + 0x50))();
        if ((cVar3 == '\0') && (cStack_39 == '\0')) {
          uVar8 = (**(code **)(*piVar4 + 0x60))();
          FUN_004128d2(uVar8);
          iVar6 = *(int *)(param_1 + 0x8c);
          fVar2 = *(float *)(iVar6 + 0x78);
          fVar1 = *(float *)(iVar6 + 0x74);
          fStack_28 = fVar1 * fStack_a4 + fVar2 * fStack_94 + fStack_28;
          fStack_24 = fVar1 * fStack_a0 + fVar2 * fStack_90 + fStack_24;
          fStack_20 = fVar1 * fStack_9c + fVar2 * fStack_8c + fStack_20;
          piStack_8 = *(int **)(iVar6 + 0x70);
          goto LAB_007282d1;
        }
        fStack_c = (float)_DAT_00d2b030;
        fStack_14 = fStack_a4 * fStack_c;
        fStack_10 = fStack_a0 * fStack_c;
        fStack_c = fStack_c * fStack_9c;
        fStack_28 = fStack_28 - fStack_14;
        fStack_24 = fStack_24 - fStack_10;
        fStack_20 = fStack_20 - fStack_c;
      }
      else if ((cStack_3a == '\0') && (cVar3 = (**(code **)(*piVar7 + 0x50))(), cVar3 == '\0')) {
        uVar8 = (**(code **)(*piVar4 + 0x60))();
        FUN_004128d2(uVar8);
        iVar6 = *(int *)(param_1 + 0x8c);
        fVar2 = *(float *)(iVar6 + 0x84);
        fVar1 = *(float *)(iVar6 + 0x80);
        fStack_28 = fVar1 * fStack_a4 + fVar2 * fStack_94 + fStack_28;
        fStack_24 = fVar1 * fStack_a0 + fStack_24 + fVar2 * fStack_90;
        fStack_20 = fVar1 * fStack_9c + fStack_20 + fVar2 * fStack_8c;
        piStack_8 = *(int **)(iVar6 + 0x7c);
LAB_007282d1:
        fStack_14 = (float)piStack_8 * fStack_b4;
        fStack_10 = (float)piStack_8 * fStack_b0;
        fStack_c = (float)piStack_8 * fStack_ac;
        fStack_28 = fStack_14 + fStack_28;
LAB_00728551:
        fStack_24 = fStack_10 + fStack_24;
        fStack_20 = fStack_c + fStack_20;
      }
      FUN_0044e15a(afStack_68);
      FUN_0044e15a(&fStack_28);
      FUN_00469c37();
      uVar8 = FUN_0084f4ff();
      FUN_0044e15a(uVar8);
      fStack_48 = fStack_34 - fStack_14;
      cStack_15 = '\0';
      fStack_44 = 0.0;
      fStack_40 = fStack_2c - fStack_c;
      FUN_0048f7f6();
      fVar10 = (float10)_CIsqrt();
      piStack_8 = (int *)(float)fVar10;
      if ((float)piStack_8 < *(float *)(*(int *)(param_1 + 0x8c) + 0xb8)) {
        cStack_15 = '\x01';
      }
      fStack_14 = fStack_54 - fStack_28;
      fStack_10 = fStack_50 - fStack_24;
      fStack_c = fStack_4c - fStack_20;
      FUN_004975df();
      iVar6 = (**(code **)(*piVar7 + 0x10))(0);
      FUN_0044e15a(iVar6 + 0x20);
      piStack_8 = (int *)(fStack_40 * fStack_c + fStack_14 * fStack_48 + fStack_44 * fStack_10);
      if ((float)piStack_8 < 0.0) {
        cStack_15 = '\x01';
      }
      if (cStack_15 == '\0') {
        fStack_14 = fStack_54 - fStack_28;
        fStack_10 = fStack_50 - fStack_24;
        fStack_c = fStack_4c - fStack_20;
        FUN_004975df();
        FUN_0044e15a(&fStack_14);
        fStack_34 = fStack_c;
        fStack_2c = -fStack_14;
        FUN_006cbde2(&fStack_34);
        FUN_004128d2(&fStack_14);
        FUN_004128d2(afStack_68);
        FUN_004128d2(&fStack_34);
        FUN_004128d2(&fStack_28);
        uVar8 = FUN_0084f4ff();
        FUN_004128d2(uVar8);
        piStack_8 = *(int **)(*(int *)(param_1 + 0x8c) + 0xb4);
        fStack_48 = fStack_130 * (float)piStack_8;
        fStack_44 = fStack_12c * (float)piStack_8;
        fStack_40 = fStack_128 * (float)piStack_8;
        cVar3 = (**(code **)(*DAT_011fd0ac + 0x70))
                          (&uStack_1c,auStack_110,auStack_74,&uStack_5c,auStack_120,&fStack_48,
                           &ppuStack_c4,1,0,0,1,0);
        if (((cStack_3a == '\0') && (cVar3 == '\0')) &&
           (*(char *)(*(int *)(param_1 + 0x8c) + 0xbc) == '\0')) {
          uVar8 = (**(code **)(*piVar7 + 0x10))(0);
          FUN_00478dfc(uVar8);
          goto LAB_00728b4e;
        }
        FUN_004128d2(&fStack_14);
        FUN_004128d2(afStack_68);
        FUN_004128d2(&fStack_34);
      }
      else {
        uVar8 = (**(code **)(*piVar7 + 0x10))(0);
        FUN_00478dfc(uVar8);
      }
      FUN_004128d2(&fStack_28);
      goto LAB_00728b4e;
    }
  }
  else {
LAB_0072896c:
    piVar5 = *(int **)(param_1 + -4);
LAB_0072896f:
    puVar9 = (undefined1 *)(**(code **)(*piVar5 + 0x78))();
LAB_00728974:
    FUN_00478dfc(puVar9);
  }
LAB_00728980:
  FUN_004975df();
  FUN_004975df();
  FUN_004975df();
  if (cStack_15 == '\0') {
    fVar2 = *(float *)(*(int *)(param_1 + 0x8c) + 0x78);
    *(float *)(param_1 + 0xc0) = *(float *)(param_1 + 0xc0) + fVar2 * *(float *)(param_1 + 0xb0);
    *(float *)(param_1 + 0xc4) = *(float *)(param_1 + 0xc4) + *(float *)(param_1 + 0xb4) * fVar2;
    *(float *)(param_1 + 200) = *(float *)(param_1 + 0xb8) * fVar2 + *(float *)(param_1 + 200);
    fVar2 = *(float *)(*(int *)(param_1 + 0x8c) + 0x74);
    *(float *)(param_1 + 0xc0) = *(float *)(param_1 + 0xc0) + fVar2 * *(float *)(param_1 + 0xa0);
    *(float *)(param_1 + 0xc4) = *(float *)(param_1 + 0xc4) + *(float *)(param_1 + 0xa4) * fVar2;
    *(float *)(param_1 + 200) = *(float *)(param_1 + 200) + *(float *)(param_1 + 0xa8) * fVar2;
    fVar2 = *(float *)(*(int *)(param_1 + 0x8c) + 0x70);
  }
  else {
    fVar2 = *(float *)(*(int *)(param_1 + 0x8c) + 0x84);
    *(float *)(param_1 + 0xc0) = *(float *)(param_1 + 0xc0) + *(float *)(param_1 + 0xb0) * fVar2;
    *(float *)(param_1 + 0xc4) = *(float *)(param_1 + 0xb4) * fVar2 + *(float *)(param_1 + 0xc4);
    *(float *)(param_1 + 200) = *(float *)(param_1 + 200) + *(float *)(param_1 + 0xb8) * fVar2;
    fVar2 = *(float *)(*(int *)(param_1 + 0x8c) + 0x80);
    *(float *)(param_1 + 0xc0) = *(float *)(param_1 + 0xc0) + fVar2 * *(float *)(param_1 + 0xa0);
    *(float *)(param_1 + 0xc4) = *(float *)(param_1 + 0xc4) + *(float *)(param_1 + 0xa4) * fVar2;
    *(float *)(param_1 + 200) = *(float *)(param_1 + 0xa8) * fVar2 + *(float *)(param_1 + 200);
    fVar2 = *(float *)(*(int *)(param_1 + 0x8c) + 0x7c);
  }
  *(float *)(param_1 + 0xc0) = *(float *)(param_1 + 0xc0) + fVar2 * *(float *)(param_1 + 0x90);
  *(float *)(param_1 + 0xc4) = *(float *)(param_1 + 0xc4) + *(float *)(param_1 + 0x94) * fVar2;
  *(float *)(param_1 + 200) = *(float *)(param_1 + 200) + *(float *)(param_1 + 0x98) * fVar2;
LAB_00728b4e:
  return param_1 + 0x90;
}


