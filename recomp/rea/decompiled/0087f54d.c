// 0087f54d FUN_0087f54d [[0087f54d, 0087f8ce]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_0087f54d(int param_1,float param_2)

{
  int *piVar1;
  float fVar2;
  float fVar3;
  char cVar4;
  float *pfVar5;
  undefined4 uVar6;
  uint uVar7;
  int *piVar8;
  int iVar9;
  float10 fVar10;
  float10 fVar11;
  float10 fVar12;
  undefined1 auStack_30 [12];
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  int iStack_18;
  float fStack_14;
  undefined8 uStack_10;
  float fStack_8;
  
  fStack_8 = *_DAT_011e4ba4;
  if (0 < *(int *)(param_1 + 0x58)) {
    fStack_8 = fStack_8 * (float)_DAT_00d43d20;
  }
  param_2 = *_DAT_011e4b74 * param_2;
  iVar9 = 0;
  if (*(int *)(*(int *)(param_1 + 0x14) + 0x74) == 0) goto LAB_0087f8c9;
  if ((param_2 < 0.0) || (*(char *)(param_1 + 0x60) != '\0')) {
LAB_0087f8b5:
    uVar6 = FUN_0087bc96();
    FUN_004128d2(uVar6);
  }
  else {
    if (*(char *)(param_1 + 0x61) != '\0') {
      if (*(char *)(param_1 + 0x62) != '\0') goto LAB_0087f8b5;
      if (((*(char *)(param_1 + 0x61) != '\0') && (*(char *)(param_1 + 0x1d) != '\0')) &&
         (0.0 < *(float *)(param_1 + 0x5c))) {
        fVar2 = *(float *)(param_1 + 0x5c) - param_2;
        uStack_10 = (double)CONCAT44(fVar2,(undefined4)uStack_10);
        *(float *)(param_1 + 0x5c) = fVar2;
        if (fVar2 <= 0.0) {
          *(undefined4 *)(param_1 + 0x5c) = 0;
          FUN_0087ea25(0);
        }
      }
    }
    if (*(char *)(param_1 + 0x1d) == '\0') {
      param_2 = param_2 + *(float *)(param_1 + 0x4c);
      uStack_10 = (double)CONCAT44(param_2,(undefined4)uStack_10);
      *(float *)(param_1 + 0x4c) = param_2;
      if (_DAT_00d2b174 < param_2 != (_DAT_00d2b174 == param_2)) {
        *(undefined4 *)(param_1 + 0x4c) = 0;
        FUN_0087dba7();
        for (piVar8 = _DAT_011e4b50; piVar8 != _DAT_011e4b54; piVar8 = piVar8 + 1) {
          if (((*piVar8 != 0) && (piVar1 = *(int **)(*piVar8 + 0x4c), piVar1 != (int *)0x0)) &&
             ((cVar4 = (**(code **)(*piVar1 + 0x14c))(), cVar4 == '\0' &&
              (cVar4 = (**(code **)(*piVar1 + 0x164))(), cVar4 != '\0')))) {
            uVar6 = (**(code **)(*piVar1 + 0x58))();
            FUN_0044e15a(uVar6);
            fVar12 = (float10)FUN_0048f7f6();
            if ((float10)_DAT_00d7218c <= fVar12) {
              FUN_0087b3b1();
              break;
            }
          }
        }
        FUN_0087dd21();
      }
    }
    else {
      fStack_24 = 0.0;
      fStack_20 = 0.0;
      iStack_18 = 0;
      fStack_1c = 0.0;
      if (*(int *)(param_1 + 100) == 0) {
        uVar6 = 0;
      }
      else {
        uVar6 = *(undefined4 *)(*(int *)(param_1 + 100) + 4);
      }
      piVar8 = &iStack_18;
      FUN_0087bc96(piVar8,uVar6);
      FUN_0091cf69(piVar8,uVar6);
      if (iStack_18 != 0) {
        fVar2 = (float)_DAT_00d784c8;
        fStack_14 = fStack_24 * fVar2;
        fVar3 = fStack_20 * fVar2;
        fVar2 = fVar2 * fStack_1c;
        uStack_10 = (double)CONCAT44(fVar2,fVar3);
        uVar7 = 0;
        if ((*(int *)(param_1 + 0xc) - *(int *)(param_1 + 8)) / 0x58 != 0) {
          do {
            pfVar5 = (float *)(*(int *)(param_1 + 8) + iVar9);
            uVar7 = uVar7 + 1;
            iVar9 = iVar9 + 0x58;
            *pfVar5 = *pfVar5 + fStack_14;
            pfVar5[1] = pfVar5[1] + fVar3;
            pfVar5[2] = pfVar5[2] + fVar2;
            pfVar5[3] = pfVar5[3] + fStack_14;
            pfVar5[4] = pfVar5[4] + fVar3;
            pfVar5[5] = fVar2 + pfVar5[5];
          } while (uVar7 < (uint)((*(int *)(param_1 + 0xc) - *(int *)(param_1 + 8)) / 0x58));
        }
      }
      fVar2 = param_2 + *(float *)(param_1 + 0x4c);
      uStack_10 = (double)CONCAT44(fVar2,(undefined4)uStack_10);
      *(float *)(param_1 + 0x4c) = fVar2;
      *(float *)(param_1 + 0x48) = *(float *)(param_1 + 0x48) + param_2;
      if (fStack_8 < fVar2 != (fStack_8 == fVar2)) {
        iVar9 = FUN_008ae610();
        uStack_10 = (double)CONCAT44(iVar9,(undefined4)uStack_10);
        *(float *)(param_1 + 0x4c) = *(float *)(param_1 + 0x4c) - (float)iVar9 * fStack_8;
        if (0 < iVar9) {
          do {
            if (0.0 < *(float *)(param_1 + 0x50)) {
              fVar2 = *(float *)(param_1 + 0x54) + fStack_8;
              uStack_10 = (double)CONCAT44(fVar2,(undefined4)uStack_10);
              *(float *)(param_1 + 0x54) = fVar2;
              if (*(float *)(param_1 + 0x50) < fVar2 != (*(float *)(param_1 + 0x50) == fVar2)) {
                *(undefined4 *)(param_1 + 0x54) = *(undefined4 *)(param_1 + 0x50);
              }
            }
            FUN_0087b786();
            FUN_0087b5f8(fStack_8);
            FUN_0087e7be();
            iVar9 = iVar9 + -1;
          } while (iVar9 != 0);
        }
      }
      uVar6 = FUN_0087bc96();
      FUN_0044e15a(uVar6);
      if (*_DAT_011e4b6c <= 0.0) {
        *(undefined1 *)(param_1 + 0x1d) = 1;
      }
      else {
        uStack_10 = (double)*_DAT_011e4b80;
        fVar10 = (float10)FUN_0048f7f6();
        fVar11 = (float10)uStack_10;
        fVar12 = (float10)uStack_10;
        uStack_10 = (double)CONCAT44((float)(fVar11 * fVar12),(undefined4)uStack_10);
        if (fVar10 <= (float10)(float)(fVar11 * fVar12)) {
          param_2 = *(float *)(param_1 + 0x38) - param_2;
          *(float *)(param_1 + 0x38) = param_2;
          if ((param_2 <= 0.0) &&
             (*(undefined4 *)(param_1 + 0x38) = 0, *(char *)(param_1 + 0x1d) != '\0')) {
            *(undefined1 *)(param_1 + 0x1d) = 0;
          }
        }
        else {
          FUN_0087b3b1();
        }
      }
      FUN_004128d2(auStack_30);
    }
    if (**(char **)(param_1 + 0x14) != '\0') {
      FUN_0087d37b();
    }
  }
LAB_0087f8c9:
  return param_1 + 0x20;
}


