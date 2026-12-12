// 00781595 FUN_00781595 [[00781595, 00781af1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_00781595(int *param_1)

{
  float fVar1;
  int iVar2;
  int iVar3;
  float fVar4;
  double dVar5;
  int *piVar6;
  undefined4 uVar7;
  int iVar8;
  float *pfVar9;
  float10 fVar10;
  float fStack_5c;
  float fStack_58;
  float fStack_4c;
  float fStack_48;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  int *piStack_c;
  float fStack_8;
  
  iVar2 = param_1[9];
  if (*(char *)(iVar2 + 0x16d) != '\0') {
    if (*(int *)(param_1[0x5c] + 0x18) == 0) {
      FUN_0091cb47();
      uVar7 = FUN_0091cc9e();
      *(undefined4 *)(param_1[0x5c] + 0x18) = uVar7;
    }
    if (*(int *)(param_1[0x5c] + 0x18) != 0) {
      FUN_00469c37();
      uVar7 = FUN_00851232();
      FUN_00478dfc(uVar7);
      uVar7 = (**(code **)(*param_1 + 0xdc))();
      FUN_0044e15a(uVar7);
      iVar8 = *(int *)(*(int *)(param_1[0x5c] + 0x18) + 0x170);
      if (iVar8 == 0) {
        fVar1 = 0.0;
      }
      else {
        fVar1 = *(float *)(iVar8 + 8);
      }
      fStack_8 = (fVar1 / (float)_DAT_00d51250) * (float)_DAT_00dcadf0;
      fVar1 = fStack_8;
      if (*(char *)(iVar2 + 0x18c) != '\0') {
        fVar1 = -fStack_8;
      }
      FUN_00850216(fVar1);
      FUN_004128d2(&fStack_1c);
      (**(code **)(*param_1 + 0xe8))(&fStack_5c);
    }
  }
  if ((((*(char *)(iVar2 + 0x138) != '\0') || (*(char *)(iVar2 + 0x159) != '\0')) &&
      (iVar8 = FUN_0091cb47(), iVar8 != 0)) &&
     (piStack_c = *(int **)(iVar8 + 0x40), piStack_c != (int *)0x0)) {
    iVar8 = param_1[0x5c];
    pfVar9 = (float *)(**(code **)(*param_1 + 0x60))();
    fStack_1c = *pfVar9 - *(float *)(iVar8 + 0xc);
    fStack_18 = pfVar9[1] - *(float *)(iVar8 + 0x10);
    fStack_14 = pfVar9[2] - *(float *)(iVar8 + 0x14);
    fVar10 = (float10)FUN_0048f7f6();
    fStack_8 = (float)fVar10;
    FUN_004975df();
    iVar8 = (**(code **)(*param_1 + 0x78))();
    fVar10 = (float10)FUN_0048f7d2(iVar8 + 0x20);
    fStack_10 = (float)fVar10;
    fVar10 = (float10)_CIsqrt();
    piVar6 = piStack_c;
    fStack_8 = -(float)fVar10 * fStack_10;
    if (*(char *)(param_1[0x5c] + 0x1c) != '\0') {
      fStack_8 = 0.0;
      *(undefined1 *)(param_1[0x5c] + 0x1c) = 0;
    }
    fVar1 = _DAT_00d7218c;
    if (*(char *)(iVar2 + 0x138) != '\0') {
      if (*(float *)(iVar2 + 0x150) != 0.0) {
        iVar8 = param_1[0x5c];
        if (*(char *)(iVar2 + 0x158) == '\0') {
          fVar4 = fStack_8 / *(float *)(iVar2 + 0x150) + *(float *)(iVar8 + 4);
        }
        else {
          fVar4 = *(float *)(iVar8 + 4) - fStack_8 / *(float *)(iVar2 + 0x150);
        }
        *(float *)(iVar8 + 4) = fVar4;
        *(float *)(param_1[0x5c] + 4) = *(float *)(iVar2 + 0x140) + *(float *)(param_1[0x5c] + 4);
        if (fVar1 < *(float *)(iVar2 + 0x148)) {
          while (iVar8 = param_1[0x5c], *(float *)(iVar2 + 0x148) < *(float *)(param_1[0x5c] + 4)) {
            *(float *)(iVar8 + 4) = *(float *)(iVar8 + 4) - *(float *)(iVar2 + 0x148);
          }
          while (*(float *)(iVar8 + 4) < 0.0) {
            *(float *)(param_1[0x5c] + 4) =
                 *(float *)(param_1[0x5c] + 4) + *(float *)(iVar2 + 0x148);
            iVar8 = param_1[0x5c];
          }
        }
        else if (*(float *)(iVar2 + 0x148) < fVar1) {
          while (iVar8 = param_1[0x5c], *(float *)(param_1[0x5c] + 4) < *(float *)(iVar2 + 0x148)) {
            fStack_10 = ABS(*(float *)(iVar2 + 0x148));
            *(float *)(iVar8 + 4) = fStack_10 + *(float *)(iVar8 + 4);
          }
          while (0.0 < *(float *)(iVar8 + 4)) {
            fStack_10 = ABS(*(float *)(iVar2 + 0x148));
            *(float *)(param_1[0x5c] + 4) = *(float *)(param_1[0x5c] + 4) - fStack_10;
            iVar8 = param_1[0x5c];
          }
        }
      }
      if (*(float *)(iVar2 + 0x14c) != 0.0) {
        pfVar9 = (float *)param_1[0x5c];
        if (*(char *)(iVar2 + 0x158) == '\0') {
          fVar4 = *pfVar9 + fStack_8 / *(float *)(iVar2 + 0x14c);
        }
        else {
          fVar4 = *pfVar9 - fStack_8 / *(float *)(iVar2 + 0x14c);
        }
        *pfVar9 = fVar4;
        *(float *)param_1[0x5c] = *(float *)(iVar2 + 0x13c) + *(float *)param_1[0x5c];
        if (*(float *)(iVar2 + 0x144) <= fVar1) {
          if (*(float *)(iVar2 + 0x144) < fVar1) {
            pfVar9 = (float *)param_1[0x5c];
            if (*pfVar9 < *(float *)(iVar2 + 0x144)) {
              do {
                fStack_10 = ABS(*(float *)(iVar2 + 0x144));
                *pfVar9 = fStack_10 + *pfVar9;
              } while (*pfVar9 < *(float *)(iVar2 + 0x144));
            }
            fVar1 = *pfVar9;
            while (0.0 < fVar1) {
              fStack_10 = ABS(*(float *)(iVar2 + 0x144));
              *pfVar9 = *pfVar9 - fStack_10;
              fVar1 = *pfVar9;
            }
          }
        }
        else {
          pfVar9 = (float *)param_1[0x5c];
          if (*(float *)(iVar2 + 0x144) < *pfVar9) {
            do {
              *pfVar9 = *pfVar9 - *(float *)(iVar2 + 0x144);
            } while (*(float *)(iVar2 + 0x144) < *pfVar9);
          }
          fVar1 = *pfVar9;
          while (fVar1 < 0.0) {
            *pfVar9 = *(float *)(iVar2 + 0x144) + *pfVar9;
            fVar1 = *pfVar9;
          }
        }
      }
      (**(code **)(*piStack_c + 0x94))
                (*(undefined4 *)(iVar2 + 0x154),*(undefined4 *)param_1[0x5c],
                 ((undefined4 *)param_1[0x5c])[1]);
    }
    dVar5 = _DAT_00d51250;
    if (*(char *)(iVar2 + 0x159) != '\0') {
      iVar8 = param_1[0x5c];
      if (*(char *)(iVar2 + 0x16c) == '\0') {
        fVar1 = (fStack_8 / (*(float *)(iVar2 + 0x168) * (float)_DAT_00d51250)) *
                (float)_DAT_00d51250 + *(float *)(iVar8 + 8);
      }
      else {
        fVar1 = *(float *)(iVar8 + 8) -
                (fStack_8 / (*(float *)(iVar2 + 0x168) * (float)_DAT_00d51250)) *
                (float)_DAT_00d51250;
      }
      while( true ) {
        fVar4 = (float)dVar5;
        *(float *)(iVar8 + 8) = fVar1;
        iVar8 = param_1[0x5c];
        if (*(float *)(param_1[0x5c] + 8) <= fVar4) break;
        fVar1 = *(float *)(iVar8 + 8) - fVar4;
      }
      while (iVar3 = param_1[0x5c], *(float *)(iVar8 + 8) < 0.0) {
        *(float *)(iVar3 + 8) = *(float *)(iVar3 + 8) + fVar4;
        iVar8 = param_1[0x5c];
      }
      piStack_c = *(int **)(iVar3 + 8);
      FUN_00469c37();
      uVar7 = FUN_00851232();
      FUN_00478dfc(uVar7);
      fVar10 = (float10)_CIcos();
      fStack_8 = (float)fVar10;
      fStack_5c = fStack_8 * *(float *)(iVar2 + 0x15c);
      fVar10 = (float10)_CIsin();
      piStack_c = (int *)(float)fVar10;
      fStack_58 = -(float)piStack_c * *(float *)(iVar2 + 0x160);
      fStack_4c = (float)piStack_c * *(float *)(iVar2 + 0x15c);
      fStack_48 = fStack_8 * *(float *)(iVar2 + 0x160);
      (**(code **)(*piVar6 + 0x9c))(*(undefined4 *)(iVar2 + 0x164),&fStack_5c);
    }
    uVar7 = (**(code **)(*param_1 + 0x60))();
    FUN_004128d2(uVar7);
  }
  return;
}


