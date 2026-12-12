// 00749026 FUN_00749026 [[00749026, 007499c4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __fastcall FUN_00749026(int *param_1)

{
  char cVar1;
  int *piVar2;
  undefined4 uVar3;
  int iVar4;
  int *piVar5;
  float fVar6;
  float10 fVar7;
  undefined1 auStack_100 [4];
  float fStack_fc;
  float fStack_f4;
  float fStack_f0;
  float fStack_ec;
  undefined1 auStack_e4 [16];
  undefined1 auStack_d4 [16];
  float fStack_c4;
  float fStack_c0;
  float fStack_bc;
  undefined4 uStack_b4;
  float fStack_b0;
  undefined4 uStack_ac;
  undefined1 auStack_a8 [4];
  float fStack_a4;
  undefined4 uStack_9c;
  undefined **ppuStack_98;
  undefined4 uStack_94;
  undefined4 uStack_90;
  undefined1 uStack_8c;
  undefined1 auStack_88 [12];
  int *piStack_7c;
  float fStack_78;
  float fStack_74;
  float fStack_70;
  int iStack_6c;
  float fStack_68;
  float fStack_64;
  float fStack_60;
  float fStack_5c;
  float fStack_58;
  float fStack_54;
  float fStack_50;
  float fStack_4c;
  float fStack_48;
  float fStack_44;
  float fStack_40;
  float fStack_3c;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  char cStack_19;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  int *piStack_8;
  
  fStack_50 = (float)param_1[9];
  piVar2 = (int *)FUN_00465d6f();
  *(undefined1 *)(param_1 + 0x11b) = 0;
  *(undefined1 *)((int)param_1 + 0x46d) = 0;
  if ((piVar2 == (int *)0x0) ||
     (piVar2 = (int *)(**(code **)(*piVar2 + 0x10))(), piVar2 == (int *)0x0)) goto LAB_007499b5;
  fStack_c = 0.0;
  piStack_7c = piVar2;
  FUN_00469c37();
  piStack_8 = (int *)(**(code **)(*piVar2 + 0x54))();
  if (piStack_8 != (int *)0x0) {
    uVar3 = (**(code **)(*piStack_8 + 0x78))();
    FUN_00478dfc(uVar3);
  }
  if (param_1[0xd] == 0) {
LAB_007490b1:
    cStack_19 = '\0';
  }
  else {
    iVar4 = (**(code **)(**(int **)(param_1[0xd] + 0x24) + 0x10))();
    cStack_19 = '\x01';
    if (iVar4 != DAT_00e99668) goto LAB_007490b1;
  }
  iVar4 = (**(code **)(*(int *)param_1[9] + 0x10))();
  if (iVar4 == DAT_00e99668) {
LAB_007490db:
    cStack_19 = '\0';
    piVar5 = (int *)FUN_0091cb47();
    piVar5 = (int *)(**(code **)(*piVar5 + 0xc))(DAT_00e99878);
    if (piVar5 != (int *)0x0) {
      fStack_c = (float)(**(code **)(*piVar5 + 0x40))();
      goto LAB_00749100;
    }
LAB_00749155:
    iStack_6c = (**(code **)(*piVar2 + 0xc4))();
    iVar4 = (**(code **)(*piVar2 + 0x54))();
    fVar6 = fStack_c;
    if (iVar4 != iStack_6c) {
      iVar4 = *(int *)(param_1[9] + 0x67c);
      piVar2 = param_1;
      if ((iVar4 != -1) && (fStack_c = 0.0, 0 < iVar4)) {
        do {
          piVar5 = (int *)piVar2[0xd];
          if (piVar5 == (int *)0x0) break;
          fStack_c = (float)((int)fStack_c + 1);
          piVar2 = piVar5;
        } while ((int)fStack_c < iVar4);
      }
      uVar3 = (**(code **)(*piVar2 + 0x78))();
LAB_0074914a:
      FUN_00478dfc(uVar3);
      fVar6 = 5.60519e-45;
    }
  }
  else {
    iVar4 = FUN_0091cb47();
    iVar4 = (**(code **)(**(int **)(iVar4 + 0x24) + 0x10))();
    if (iVar4 == DAT_00e99668) goto LAB_007490db;
LAB_00749100:
    if (cStack_19 == '\0') goto LAB_00749155;
    iVar4 = (**(code **)(*piStack_7c + 0x54))();
    if (iVar4 == 0) {
LAB_00749131:
      piStack_8 = (int *)(**(code **)(*piStack_7c + 0xc4))();
      fVar6 = 5.60519e-45;
      if (piStack_8 == (int *)0x0) goto LAB_007491a5;
      uVar3 = (**(code **)(*piStack_8 + 0x78))();
      goto LAB_0074914a;
    }
    iVar4 = (**(code **)(*piStack_7c + 0x54))();
    iVar4 = (**(code **)(**(int **)(iVar4 + 0x24) + 0x10))();
    if (iVar4 != DAT_00e99880) goto LAB_00749131;
    fVar6 = 7.00649e-45;
  }
LAB_007491a5:
  param_1[0xa6] = *(int *)((int)fStack_50 + 0x3b0 + (int)fVar6 * 4);
  if (piStack_8 != (int *)0x0) {
    FUN_0044e15a(&fStack_c4);
    FUN_0044e15a(auStack_d4);
    fStack_c = *(float *)((int)fStack_50 + 0x620 + (int)fVar6 * 4);
    fStack_34 = fStack_4c * fStack_c;
    fStack_30 = fStack_48 * fStack_c;
    fStack_2c = fStack_44 * fStack_c;
    fVar7 = (float10)(**(code **)(*piStack_8 + 0x90))();
    fStack_c = (float)fVar7;
    fStack_4c = fStack_4c * fStack_c + fStack_18;
    fStack_48 = fStack_14 + fStack_48 * fStack_c;
    fStack_44 = fStack_10 + fStack_44 * fStack_c;
    fStack_40 = fStack_4c + fStack_34;
    fStack_3c = fStack_48 + fStack_30;
    fStack_38 = fStack_44 + fStack_2c;
    FUN_004128d2(&fStack_40);
    fStack_c = *(float *)((int)fStack_50 + 0x638 + (int)fVar6 * 4);
    FUN_0044e15a(auStack_e4);
    fStack_34 = fStack_4c * fStack_c;
    fStack_30 = fStack_48 * fStack_c;
    fStack_2c = fStack_44 * fStack_c;
    fStack_40 = fStack_34 + fStack_18;
    fStack_3c = fStack_30 + fStack_14;
    fStack_38 = fStack_2c + fStack_10;
    FUN_004128d2(&fStack_40);
    FUN_0044e15a(&fStack_c4);
    fStack_c = *(float *)((int)fStack_50 + 0x650 + (int)fVar6 * 4);
    fStack_34 = fStack_4c * fStack_c;
    fStack_30 = fStack_48 * fStack_c;
    fStack_2c = fStack_44 * fStack_c;
    fStack_40 = fStack_34 + fStack_5c;
    fStack_3c = fStack_58 + fStack_30;
    fStack_38 = fStack_54 + fStack_2c;
    FUN_004128d2(&fStack_40);
    fStack_c = 0.0;
    fStack_4c = fStack_5c - fStack_18;
    fStack_48 = fStack_58 - fStack_14;
    fStack_44 = fStack_54 - fStack_10;
    uVar3 = FUN_0084f4ff();
    FUN_0044e15a(uVar3);
    fStack_68 = 0.0;
    fStack_64 = 0.0;
    fStack_60 = 0.0;
    uVar3 = FUN_0084f4ff();
    FUN_0044e15a(uVar3);
    uStack_94 = FUN_0091cb47();
    fStack_70 = (float)_DAT_00e1ea50;
    fStack_78 = fStack_f4 * fStack_70;
    fStack_74 = fStack_f0 * fStack_70;
    ppuStack_98 = &PTR_FUN_00dfbe74;
    uStack_90 = 0x100;
    uStack_8c = 0;
    fStack_70 = fStack_70 * fStack_ec;
    iStack_6c = 0;
    cStack_19 = '\0';
    cVar1 = (**(code **)(*DAT_011fd0ac + 0x70))
                      (&fStack_c,&fStack_68,auStack_88,&iStack_6c,&fStack_18,&fStack_78,&ppuStack_98
                       ,1,0,0,1,0);
    if (cVar1 != '\0') {
      fStack_28 = fStack_68 - fStack_18;
      fStack_24 = fStack_64 - fStack_14;
      fStack_20 = fStack_60 - fStack_10;
      fStack_34 = fStack_78 + fStack_18;
      fStack_30 = fStack_74 + fStack_14;
      fStack_2c = fStack_70 + fStack_10;
      fStack_40 = fStack_18 - fStack_34;
      fStack_3c = fStack_14 - fStack_30;
      fStack_38 = fStack_10 - fStack_2c;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      fStack_50 = (float)fVar7;
      piStack_8 = (int *)fStack_50;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      piStack_8 = (int *)(fStack_50 - (float)fVar7);
      fStack_34 = -fStack_78;
      fStack_30 = -fStack_74;
      fStack_2c = -fStack_70;
      fStack_40 = fStack_34 * (float)piStack_8;
      fStack_3c = fStack_30 * (float)piStack_8;
      fStack_38 = fStack_2c * (float)piStack_8;
      fStack_18 = fStack_40 + fStack_18;
      fStack_14 = fStack_3c + fStack_14;
      fStack_10 = fStack_38 + fStack_10;
      fStack_28 = fStack_5c - fStack_18;
      fStack_24 = fStack_58 - fStack_14;
      fStack_20 = fStack_54 - fStack_10;
      FUN_004128d2(&fStack_28);
    }
    fStack_28 = -fStack_78;
    fStack_24 = -fStack_74;
    fStack_20 = -fStack_70;
    cVar1 = (**(code **)(*DAT_011fd0ac + 0x70))
                      (&fStack_c,&fStack_68,auStack_88,&iStack_6c,&fStack_18,&fStack_28,&ppuStack_98
                       ,1,0,0,1,0);
    if (cVar1 != '\0') {
      fStack_40 = fStack_68 - fStack_18;
      fStack_3c = fStack_64 - fStack_14;
      fStack_38 = fStack_60 - fStack_10;
      fStack_34 = fStack_78 + fStack_18;
      fStack_30 = fStack_74 + fStack_14;
      fStack_2c = fStack_70 + fStack_10;
      fStack_28 = fStack_18 - fStack_34;
      fStack_24 = fStack_14 - fStack_30;
      fStack_20 = fStack_10 - fStack_2c;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      fStack_50 = (float)fVar7;
      piStack_8 = (int *)fStack_50;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      piStack_8 = (int *)(fStack_50 - (float)fVar7);
      fStack_34 = fStack_78 * (float)piStack_8;
      fStack_30 = fStack_74 * (float)piStack_8;
      fStack_2c = fStack_70 * (float)piStack_8;
      fStack_18 = fStack_34 + fStack_18;
      fStack_14 = fStack_30 + fStack_14;
      fStack_10 = fStack_2c + fStack_10;
      fStack_28 = fStack_5c - fStack_18;
      fStack_24 = fStack_58 - fStack_14;
      fStack_20 = fStack_54 - fStack_10;
      FUN_004128d2(&fStack_28);
    }
    fStack_28 = -fStack_4c;
    fStack_24 = -fStack_48;
    fStack_20 = -fStack_44;
    FUN_0044e15a(&fStack_4c);
    FUN_004975df();
    piStack_8 = (int *)0x0;
    cVar1 = (**(code **)(*DAT_011fd0ac + 0x70))
                      (&fStack_c,&fStack_68,auStack_88,&iStack_6c,&fStack_5c,&fStack_28,&ppuStack_98
                       ,1,0,0,1,0);
    if (cVar1 != '\0') {
      fStack_2c = (float)_DAT_00d2b030;
      fStack_34 = fStack_40 * fStack_2c;
      fStack_30 = fStack_3c * fStack_2c;
      fStack_2c = fStack_2c * fStack_38;
      fStack_28 = fStack_34 + fStack_68;
      fStack_24 = fStack_30 + fStack_64;
      fStack_20 = fStack_2c + fStack_60;
      FUN_004128d2(&fStack_28);
      fStack_28 = fStack_68 - fStack_c4;
      fStack_24 = fStack_64 - fStack_c0;
      fStack_20 = fStack_60 - fStack_bc;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      fStack_50 = (float)fVar7;
      piStack_8 = (int *)fStack_50;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      piStack_8 = (int *)((float)fVar7 - fStack_50);
      if ((float)piStack_8 < 0.0) {
        piStack_8 = (int *)0x0;
      }
      fStack_18 = fStack_18 + 0.0;
      fStack_14 = fStack_14 + (float)piStack_8;
      fStack_10 = fStack_10 + 0.0;
      fStack_28 = fStack_5c - fStack_18;
      fStack_24 = fStack_58 - fStack_14;
      fStack_20 = fStack_54 - fStack_10;
      FUN_004128d2(&fStack_28);
    }
    FUN_0044e15a(&fStack_18);
    fStack_a4 = fStack_a4 - (float)piStack_8;
    uStack_b4 = 0;
    fStack_b0 = (float)piStack_8 + (float)_DAT_00e1ea48;
    uStack_ac = 0;
    cVar1 = (**(code **)(*DAT_011fd0ac + 0x70))
                      (&fStack_c,auStack_100,auStack_88,&iStack_6c,auStack_a8,&uStack_b4,
                       &ppuStack_98,1,0,0,1,0);
    if (cVar1 != '\0') {
      fStack_18 = fStack_40 * (float)_DAT_00d51230 + fStack_18;
      fStack_10 = (float)_DAT_00d51230 * fStack_38 + fStack_10;
      fStack_14 = fStack_fc - (float)_DAT_00e1ea48;
    }
    uStack_9c = 0;
    fStack_28 = fStack_5c - fStack_4c;
    fStack_24 = fStack_58 - fStack_48;
    fStack_20 = fStack_54 - fStack_44;
    cVar1 = (**(code **)(*DAT_011d8368 + 0x8c))
                      (&fStack_5c,&fStack_28,&fStack_68,&uStack_9c,auStack_88,&cStack_19,1);
    if (cVar1 != '\0') {
      FUN_0044e15a(&fStack_4c);
      FUN_004975df();
      fStack_2c = (float)_DAT_00d6c198;
      fStack_34 = fStack_40 * fStack_2c;
      fStack_30 = fStack_3c * fStack_2c;
      fStack_2c = fStack_2c * fStack_38;
      fStack_28 = fStack_34 + fStack_68;
      fStack_24 = fStack_30 + fStack_64;
      fStack_20 = fStack_2c + fStack_60;
      FUN_004128d2(&fStack_28);
      fStack_28 = fStack_68 - fStack_c4;
      fStack_24 = fStack_64 - fStack_c0;
      fStack_20 = fStack_60 - fStack_bc;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      fStack_50 = (float)fVar7;
      piStack_8 = (int *)fStack_50;
      FUN_0048f7f6();
      fVar7 = (float10)_CIsqrt();
      piStack_8 = (int *)(float)fVar7;
      fVar6 = (float)piStack_8 - fStack_50;
      if (fVar6 < 0.0) {
        fVar6 = 0.0;
      }
      fStack_18 = fStack_18 + 0.0;
      fStack_14 = fVar6 + fStack_14;
      fStack_10 = fStack_10 + 0.0;
      fStack_28 = fStack_5c - fStack_18;
      fStack_24 = fStack_58 - fStack_14;
      fStack_20 = fStack_54 - fStack_10;
      FUN_004128d2(&fStack_28);
    }
    FUN_004975df();
    fStack_30 = 0.0;
    fStack_34 = fStack_44;
    fStack_2c = -fStack_4c;
    FUN_004975df();
    FUN_006cbde2(&fStack_34);
    FUN_004975df();
    FUN_004128d2(&fStack_18);
    FUN_004128d2(&fStack_34);
    FUN_004128d2(&fStack_28);
    FUN_004128d2(&fStack_4c);
    FUN_00473d18(&fStack_f4);
    FUN_007481ea(piStack_7c);
  }
LAB_007499b5:
  return param_1 + 0xd6;
}


