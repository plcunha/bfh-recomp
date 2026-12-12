// 006e8895 FUN_006e8895 [[006e8895, 006e91d3]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006e8895(int *param_1,undefined4 param_2,float param_3)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  float fVar4;
  undefined4 uVar5;
  int *piVar6;
  float *pfVar7;
  int iVar8;
  int *piVar9;
  float fVar10;
  int *piVar11;
  float10 fVar12;
  undefined1 auStack_50 [12];
  int iStack_44;
  float fStack_40;
  float fStack_3c;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  int *piStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  char cStack_5;
  
  iVar2 = (**(code **)(*param_1 + 0x180))();
  if (iVar2 != 0) {
    FUN_00780e5a(param_2,param_3);
  }
  if (((uint)param_3 & 4) != 0) {
    return;
  }
  if (*(char *)((int)param_1 + 0x1e1) != '\0') {
    return;
  }
  fVar10 = 0.0;
  if ((_DAT_0116f628 != (int *)0x0) && (iVar2 = (**(code **)(*_DAT_0116f628 + 0x178))(), iVar2 == 2)
     ) {
    cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if ((cVar1 == '\0') && (iVar2 = (**(code **)(*param_1 + 0xd0))(), iVar2 != 0)) {
      FUN_006e6e12();
    }
    else {
      (**(code **)(*_DAT_0116e390 + 0xa4))(param_1);
    }
  }
  cStack_5 = '\0';
  if ((char)param_1[0x98] != '\0') {
    piVar11 = param_1 + 0x7f;
    *piVar11 = *piVar11 + -1;
    if (*piVar11 == -1) {
      (**(code **)(*(int *)param_1[0x13] + 0x5c))(param_1 + 0x80);
      (**(code **)(*param_1 + 100))(param_1 + 0x83);
    }
  }
  cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
  if ((cVar1 != '\0') ||
     (iVar2 = (**(code **)(*(int *)param_1[0x69] + 0x88))(), *(int *)(iVar2 + 0x14) == 0)) {
    piStack_18 = (int *)0x0;
    uVar3 = FUN_008649c7();
    if ((uint)(*(int *)(param_1[0x69] + 0x308) + param_1[0x88]) <= uVar3) {
      if ((int *)param_1[0x6c] != (int *)0x0) {
        fVar4 = (float)(**(code **)(*(int *)param_1[0x6c] + 0x24))();
        (**(code **)(*(int *)param_1[0x6c] + 0x14))(param_2,param_3);
        fVar10 = (float)(**(code **)(*(int *)param_1[0x6c] + 0x24))();
        fStack_34 = fVar10;
        piStack_18 = (int *)(**(code **)(*(int *)param_1[0x6c] + 0x28))();
        if ((((fVar10 != 0.0) && (fVar10 != fVar4)) && (cVar1 = FUN_006b07a2(), cVar1 != '\0')) &&
           (iVar2 = FUN_0091cb47(), iVar2 != 0)) {
          iStack_44 = param_1[0x65];
          uVar5 = (**(code **)(*(int *)(iVar2 + 0x194) + 0x54))();
          (**(code **)(iStack_44 + 0x50))(uVar5);
          iStack_44 = param_1[0x65];
          uVar5 = (**(code **)(*(int *)(iVar2 + 0x194) + 100))();
          (**(code **)(iStack_44 + 0x60))(uVar5);
          fVar10 = fStack_34;
        }
      }
      if ((int *)param_1[0x6d] != (int *)0x0) {
        cVar1 = (**(code **)(*(int *)param_1[0x6d] + 0x30))();
        if (cVar1 == '\0') {
          if ((fVar10 != 0.0) && (iVar2 = (**(code **)(*(int *)param_1[0x6d] + 0x28))(), iVar2 == 0)
             ) {
            iVar2 = *(int *)param_1[0x6d];
            iVar8 = FUN_008649c7();
            (**(code **)(iVar2 + 0x24))(iVar8 + (int)piStack_18);
          }
        }
        else {
          iVar2 = (**(code **)(*(int *)param_1[0x6d] + 0x28))();
          if (fVar10 == 0.0) {
            if (iVar2 != 0) {
              FUN_006e5c1b();
            }
          }
          else if (iVar2 == 0) {
            FUN_006e5b94();
          }
        }
        (**(code **)(*(int *)param_1[0x6d] + 0x20))(fVar10);
        if (*(char *)((int)param_1 + 0x26b) != '\0') {
          cStack_5 = (**(code **)(*(int *)param_1[0x6d] + 0x14))(param_2,param_3);
        }
      }
    }
    if ((int *)param_1[0x6a] != (int *)0x0) {
      (**(code **)(*(int *)param_1[0x6a] + 0x14))(param_2,param_3);
    }
    uVar3 = FUN_008649c7();
    if ((uint)(*(int *)(param_1[0x69] + 0x308) + param_1[0x88]) <= uVar3) {
      piVar11 = (int *)param_1[0x6b];
      if (piVar11 != (int *)0x0) {
        (**(code **)(*piVar11 + 0x24))(fVar10);
        (**(code **)(*(int *)param_1[0x6b] + 0x14))(param_2,param_3);
      }
    }
  }
  if ((*(char *)((int)param_1 + 0x269) != '\0') && ((int *)param_1[0x6a] != (int *)0x0)) {
    (**(code **)(*(int *)param_1[0x6a] + 0x14))(param_2,param_3);
  }
  iVar2 = param_1[0x95];
  if (iVar2 == 0) {
    iVar2 = 0;
  }
  else {
    iVar2 = *(int *)(iVar2 + 4);
  }
  if (iVar2 != 0) {
    iVar2 = param_1[0x95];
    if (iVar2 == 0) {
      piVar11 = (int *)0x0;
    }
    else {
      piVar11 = *(int **)(iVar2 + 4);
    }
    piVar6 = (int *)(**(code **)(*piVar11 + 0xc))(_DAT_00e9958c);
    piVar9 = (int *)piVar6[0x13];
    piStack_18 = (int *)param_1[0x13];
    pfVar7 = (float *)(**(code **)(*param_1 + 0x60))();
    fStack_14 = (float)param_1[0x83] - *pfVar7;
    fStack_10 = (float)param_1[0x84] - pfVar7[1];
    fStack_c = (float)param_1[0x85] - pfVar7[2];
    FUN_0048f7f6();
    fVar12 = (float10)_CIsqrt();
    if (((char)param_1[0x92] != '\0') || (*(float *)(param_1[0x69] + 0x300) < (float)fVar12)) {
      if (piStack_18 != (int *)0x0) {
        if (piVar9 == (int *)0x0) goto LAB_006e8e34;
        iVar2 = *piVar9;
        uVar5 = (**(code **)(*piStack_18 + 0x58))();
        (**(code **)(iVar2 + 0x5c))(uVar5);
      }
    }
    else if ((DAT_0111ff7f != '\0') && (piVar11[0x1a] < 0)) {
      pfVar7 = (float *)(**(code **)(*piVar11 + 0x6c))(&fStack_30);
      fStack_14 = *pfVar7 - (float)param_1[0x83];
      fStack_10 = pfVar7[1] - (float)param_1[0x84];
      fStack_c = pfVar7[2] - (float)param_1[0x85];
      fVar12 = (float10)FUN_00406680((float)fVar12 / *(float *)(param_1[0x69] + 0x300),0,0x3f800000)
      ;
      fStack_1c = (float)((float10)1 - fVar12);
      fStack_24 = fStack_14 * fStack_1c;
      fStack_20 = fStack_10 * fStack_1c;
      fStack_1c = fStack_c * fStack_1c;
      pfVar7 = (float *)(**(code **)(*piVar6 + 0x60))();
      fStack_10 = pfVar7[1] + fStack_20;
      fStack_34 = pfVar7[2] + fStack_1c;
      fStack_14 = fStack_24 + *pfVar7;
      fStack_c = fStack_34;
      (**(code **)(*piVar6 + 100))(&fStack_14);
    }
    if (piVar9 != (int *)0x0) {
      uVar5 = (**(code **)(*piVar9 + 0x58))();
      FUN_0044e15a(uVar5);
      fVar12 = (float10)FUN_0048f7f6();
      if ((float10)_DAT_00dfd2a0 < fVar12) {
        fStack_30 = 0.0;
        fStack_2c = 1.0;
        fStack_28 = 0.0;
        fStack_24 = 0.0;
        fStack_20 = 0.0;
        fStack_1c = 0.0;
        fStack_14 = 0.0;
        fStack_10 = 0.0;
        fStack_c = 0.0;
        FUN_004975df();
        if (((float)_DAT_00dcade0 <= ABS(fStack_40)) || ((float)_DAT_00dcade0 <= ABS(fStack_38))) {
          uVar5 = FUN_006cbde2(&fStack_40);
          FUN_004128d2(uVar5);
          uVar5 = FUN_006cbde2(&fStack_24);
          FUN_004128d2(uVar5);
        }
        else {
          fStack_40 = 0.0;
          if (fStack_3c <= 0.0) {
            fStack_3c = _DAT_00d2b170;
            fStack_38 = 0.0;
            fStack_24 = 1.0;
            fStack_c = 1.0;
            fStack_20 = 0.0;
            fStack_1c = 0.0;
            fStack_14 = 0.0;
            fStack_10 = 0.0;
          }
          else {
            fStack_3c = 1.0;
            fStack_24 = 1.0;
            fStack_38 = 0.0;
            fStack_20 = 0.0;
            fStack_1c = 0.0;
            fStack_14 = 0.0;
            fStack_10 = 0.0;
            fStack_c = _DAT_00d2b170;
          }
        }
        iVar8 = (**(code **)(*piVar6 + 0x78))();
        iVar2 = *piVar6;
        uVar5 = FUN_006e98c6(&fStack_24,&fStack_14,&fStack_40,iVar8 + 0x30);
        (**(code **)(iVar2 + 0x80))(uVar5);
      }
    }
  }
LAB_006e8e34:
  piVar11 = (int *)param_1[0x13];
  if (((piVar11 != (int *)0x0) && (0.0 < *(float *)(param_1[0x69] + 0x318))) &&
     (*(char *)((int)param_1 + 0x26b) != '\0')) {
    if ((((int *)param_1[0x6d] != (int *)0x0) && (cStack_5 != '\0')) &&
       (iVar2 = (**(code **)(*(int *)param_1[0x6d] + 0x3c))(), iVar2 != 0)) {
      piVar9 = (int *)(**(code **)(*param_1 + 0xc))(_DAT_00e9958c);
      (**(code **)(*piVar11 + 0x58))();
      FUN_0048f7f6();
      fVar12 = (float10)_CIsqrt();
      fVar10 = (float)fVar12;
      if ((piVar9 != (int *)0x0) && (*(char *)(param_1[0x69] + 0x331) != '\0')) {
        uVar5 = (**(code **)(*piVar9 + 0x60))();
        FUN_004128d2(uVar5);
        (**(code **)(*piVar9 + 0x80))(iVar2);
        (**(code **)(*piVar11 + 0x148))(0);
        fStack_30 = *(float *)(iVar2 + 0x20) * fVar10;
        fStack_2c = *(float *)(iVar2 + 0x24) * fVar10;
        fStack_28 = *(float *)(iVar2 + 0x28) * fVar10;
        (**(code **)(*piVar11 + 0x5c))(&fStack_30);
      }
    }
    iVar2 = (**(code **)(*param_1 + 0x78))();
    FUN_0044e15a(iVar2 + 0x20);
    uVar5 = (**(code **)(*piVar11 + 0x58))();
    FUN_0044e15a(uVar5);
    FUN_0048f7f6();
    fVar12 = (float10)_CIsqrt();
    fVar10 = (float)fVar12;
    FUN_004975df();
    piStack_18 = (int *)((fStack_c * fStack_1c + fStack_14 * fStack_24 + fStack_10 * fStack_20) *
                        fVar10);
    param_3 = *(float *)(param_1[0x69] + 800);
    if ((int *)param_1[0x6d] != (int *)0x0) {
      fVar12 = (float10)(**(code **)(*(int *)param_1[0x6d] + 0x34))();
      if (((float10)_DAT_00d259c4 <= fVar12) &&
         (cVar1 = (**(code **)(*(int *)param_1[0x6d] + 0x44))(), cVar1 == '\0')) {
        fVar12 = (float10)(**(code **)(*(int *)param_1[0x6d] + 0x34))();
        param_3 = (float)fVar12;
      }
      cVar1 = (**(code **)(*(int *)param_1[0x6d] + 0x2c))();
      if ((((cVar1 != '\0') && (iVar2 = (**(code **)(*(int *)param_1[0x6d] + 0x28))(), iVar2 == 0))
          || (param_3 < fVar10 != (param_3 == fVar10))) ||
         ((cVar1 = (**(code **)(*(int *)param_1[0x6d] + 0x2c))(), cVar1 == '\0' &&
          ((float)piStack_18 < 0.0)))) {
        if ((float)piStack_18 <= 0.0) {
          return;
        }
        iVar2 = param_1[0x69];
        if (*(float *)(iVar2 + 0x31c) <= 0.0) {
          return;
        }
        if ((param_1[0x6d] == 0) || (cStack_5 == '\0')) {
          if (*(char *)(iVar2 + 0x331) == '\0') {
            return;
          }
        }
        else if (*(char *)(iVar2 + 0x331) == '\0') {
          param_3 = -*(float *)(iVar2 + 0x31c);
          fStack_30 = fStack_24 * param_3;
          fStack_2c = fStack_20 * param_3;
          fStack_28 = fStack_1c;
          goto LAB_006e90a7;
        }
        param_3 = -*(float *)(iVar2 + 0x31c);
        fStack_30 = fStack_14 * param_3;
        fStack_2c = fStack_10 * param_3;
        fStack_28 = fStack_c;
LAB_006e90a7:
        fStack_28 = fStack_28 * param_3;
        iVar2 = *piVar11;
        uVar5 = FUN_0084f4ff(&fStack_30);
        (**(code **)(iVar2 + 0xa4))(uVar5);
        return;
      }
    }
    if ((fVar10 <= param_3) && (0.0 < param_3)) {
      (**(code **)(*piVar11 + 0x160))();
      if (((int *)param_1[0x6d] == (int *)0x0) ||
         ((cStack_5 == '\0' || (*(char *)(param_1[0x69] + 0x331) != '\0')))) {
        if (*(char *)(param_1[0x69] + 0x331) == '\0') goto LAB_006e9190;
        fStack_28 = *(float *)(param_1[0x69] + 0x318);
        fStack_30 = fStack_28 * fStack_14;
        fStack_2c = fStack_10 * fStack_28;
        fStack_28 = fStack_c * fStack_28;
      }
      else {
        fVar10 = *(float *)(param_1[0x69] + 0x318);
        pfVar7 = (float *)(**(code **)(*(int *)param_1[0x6d] + 0x40))(auStack_50);
        fStack_2c = pfVar7[1] * fVar10;
        fStack_28 = pfVar7[2] * fVar10;
        fStack_30 = fVar10 * *pfVar7;
        fStack_34 = fStack_28;
      }
      iVar2 = *piVar11;
      uVar5 = FUN_0084f4ff(&fStack_30);
      (**(code **)(iVar2 + 0xa4))(uVar5);
    }
  }
LAB_006e9190:
  if (0 < param_1[0x9e]) {
    (**(code **)(*param_1 + 0x60))();
    FUN_004a43e1();
    iVar2 = FUN_008ae610();
    if (param_1[0x9e] <= iVar2) {
      (**(code **)(param_1[0x65] + 0x14))(0);
    }
  }
  return;
}


