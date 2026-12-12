// 007127df FUN_007127df [[007127df, 00712985]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007127df(int param_1)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  int iVar4;
  int *piVar5;
  float10 fVar6;
  float fVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  undefined4 uVar11;
  undefined4 uVar12;
  undefined4 uVar13;
  undefined4 uVar14;
  undefined4 uVar15;
  undefined4 uVar16;
  undefined4 uVar17;
  undefined4 uVar18;
  undefined4 uVar19;
  undefined1 auStack_30 [16];
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  iVar1 = FUN_0091cb47();
  if (0.0 < *(float *)(*(int *)(param_1 + 100) + 0xc)) {
    piVar5 = *(int **)(iVar1 + 0x4c);
    if (piVar5 != (int *)0x0) {
      (**(code **)(*piVar5 + 0x160))();
      iVar2 = (**(code **)(**(int **)(param_1 + -4) + 0x78))();
      fStack_14 = -*(float *)(iVar2 + 0x20);
      iVar1 = *piVar5;
      fStack_10 = -*(float *)(iVar2 + 0x24);
      fStack_c = -*(float *)(iVar2 + 0x28);
      fStack_8 = *(float *)(*(int *)(param_1 + 100) + 0xc);
      fStack_20 = fStack_14 * fStack_8;
      fStack_1c = fStack_8 * fStack_10;
      fStack_18 = fStack_c * fStack_8;
      uVar3 = (**(code **)(**(int **)(param_1 + -4) + 0x60))(&fStack_20);
      (**(code **)(iVar1 + 0xa0))(uVar3);
    }
    iVar1 = *(int *)(param_1 + 100);
    if (_DAT_00d2b0b0 < *(float *)(iVar1 + 0xc)) {
      uVar19 = 0;
      uVar18 = 1;
      uVar17 = 0x3f800000;
      uVar16 = 0;
      uVar3 = *(undefined4 *)(iVar1 + 0xc);
      uVar15 = 0;
      piVar5 = *(int **)(param_1 + -4);
      uVar14 = 0;
      uVar13 = 0;
      uVar12 = 0;
      uVar11 = 0;
      uVar10 = 0;
      uVar9 = 0;
      uVar8 = 0;
      fVar6 = (float10)FUN_0050104d(_DAT_00e0b408,*(undefined4 *)(iVar1 + 0xc));
      fVar7 = (float)fVar6;
      (**(code **)(*piVar5 + 0x60))
                (fVar7,uVar8,uVar9,uVar10,uVar11,uVar12,uVar13,uVar14,uVar3,uVar15,uVar16,uVar17,
                 uVar18,uVar19);
      FUN_006cf4b6(fVar7,uVar8,uVar9,uVar10,uVar11,uVar12,uVar13,uVar14,uVar3,uVar15,uVar16,uVar17,
                   uVar18,uVar19);
    }
  }
  if ((*(int *)(param_1 + 0x5c) == 0) && (*(int *)(param_1 + 0x60) == 0)) {
    uVar3 = (**(code **)(**(int **)(param_1 + -4) + 0xe4))();
    FUN_00473d18(uVar3);
    FUN_004128d2(auStack_30);
  }
  iVar1 = FUN_008649c7();
  iVar2 = FUN_008ae646();
  *(int *)(param_1 + 0x5c) = iVar1 - iVar2;
  iVar4 = FUN_008ae646();
  *(int *)(param_1 + 0x60) = (iVar1 - iVar2) - iVar4;
  piVar5 = (int *)FUN_00465d6f();
  if (piVar5 != (int *)0x0) {
    iVar1 = (**(code **)(*piVar5 + 0x4c))();
    if (iVar1 == 0) {
      iVar1 = 0;
    }
    else {
      iVar1 = iVar1 + -600;
    }
    if ((iVar1 != 0) && (iVar1 = *(int *)(param_1 + 100), 0.0 < *(float *)(iVar1 + 0x28))) {
      FUN_00747cc4(*(undefined4 *)(iVar1 + 0x24),*(undefined4 *)(iVar1 + 0x28));
    }
  }
  return;
}


