// 00878bee FUN_00878bee [[00878bee, 00878e64]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00878bee(int param_1,float param_2,undefined4 *param_3)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined1 *puVar6;
  uint uVar7;
  undefined4 uVar8;
  bool bVar9;
  float10 fVar10;
  undefined1 auStack_28 [12];
  undefined1 auStack_1c [12];
  float fStack_10;
  float fStack_c;
  char cStack_5;
  
  fStack_10 = 0.0;
  fStack_c = 0.0;
  if ((0.0 < *(float *)(param_1 + 0x60)) &&
     (param_2 = *(float *)(param_1 + 0x60) - param_2, *(float *)(param_1 + 0x60) = param_2,
     param_2 < 0.0)) {
    *(undefined4 *)(param_1 + 0x60) = 0;
  }
  if (param_3 != (undefined4 *)0x0) {
    *param_3 = 0xffffffff;
  }
  piVar2 = (int *)(**(code **)(*(int *)(*(int *)(param_1 + 4) + 0x194) + 0x10))();
  if (((piVar2 != (int *)0x0) && (iVar3 = (**(code **)(*piVar2 + 0x54))(), iVar3 != 0)) &&
     (*(int **)(iVar3 + 0x24) != (int *)0x0)) {
    piVar2 = (int *)(**(code **)(**(int **)(iVar3 + 0x24) + 0xc))(DAT_00e99828);
    if (piVar2 == (int *)0x0) {
      iVar3 = (**(code **)(**(int **)(iVar3 + 0x24) + 0x10))();
      if (iVar3 == DAT_00e99668) goto LAB_00878c92;
    }
    else {
      fVar10 = (float10)(**(code **)(*piVar2 + 0x154))();
      if (fVar10 < (float10)_DAT_00d2b098 != (fVar10 == (float10)_DAT_00d2b098)) {
LAB_00878c92:
        (**(code **)(*DAT_011e2548 + 0x98))();
      }
    }
  }
  cVar1 = FUN_00878b53();
  if (cVar1 == '\0') {
    return;
  }
  FUN_00724cc1(&fStack_10,&fStack_c);
  piVar2 = *(int **)(*(int *)(param_1 + 4) + 0x4c);
  if (piVar2 == (int *)0x0) {
    return;
  }
  (**(code **)(*piVar2 + 100))();
  FUN_0048f7f6();
  fVar10 = (float10)_CIsqrt();
  *(float *)(param_1 + 0x58) = (float)fVar10;
  iVar3 = *(int *)(*(int *)(param_1 + 4) + 0x50);
  if (iVar3 == 0) {
    return;
  }
  iVar4 = (**(code **)(*(int *)(*(int *)(param_1 + 4) + 0x19c) + 0x40))();
  cStack_5 = iVar4 == 3;
  iVar5 = (**(code **)(*(int *)(*(int *)(param_1 + 4) + 0x19c) + 0x8c))();
  if (((cStack_5 == '\0') && (*(char *)(iVar3 + 0xf9) == '\0')) && (iVar5 == 0)) {
    return;
  }
  if (iVar5 == 0) {
    uVar8 = (**(code **)(*(int *)(*(int *)(param_1 + 4) + 0x19c) + 100))();
  }
  else {
    uVar8 = 0x19c8;
  }
  FUN_00878a7c(uVar8);
  bVar9 = fStack_c < fStack_10 * (float)_DAT_00d2b030;
  if ((float)_DAT_00d6c198 <= *(float *)(param_1 + 0x58)) {
    if (bVar9 == (bool)*(char *)(param_1 + 0x5c)) goto LAB_00878e58;
    if (param_3 != (undefined4 *)0x0) {
      *param_3 = uVar8;
    }
    if (iVar4 == 0) {
      cVar1 = (**(code **)(*(int *)(*(int *)(param_1 + 4) + 0x194) + 0x120))();
      uVar7 = -(uint)(cVar1 != '\0') & 3;
    }
    else if (iVar4 == 1) {
      uVar7 = 1;
    }
    else if (iVar4 == 2) {
      uVar7 = 2;
    }
    else {
      if (iVar4 != 3) {
        return;
      }
      cVar1 = (**(code **)(*(int *)(*(int *)(param_1 + 4) + 0x194) + 0x120))();
      uVar7 = (cVar1 != '\0') + 6;
    }
    piVar2 = (int *)(param_1 + 8 + uVar7 * 4);
    if (cStack_5 == '\0') {
      if (*piVar2 != 0) {
        (**(code **)(*(int *)*piVar2 + 0x14))();
      }
      goto LAB_00878e58;
    }
    if (*piVar2 == 0) goto LAB_00878e58;
    piVar2 = (int *)*piVar2;
    cVar1 = *(char *)(param_1 + 0x5c);
    puVar6 = auStack_28;
  }
  else {
    if (((cStack_5 == '\0') || (cVar1 = *(char *)(param_1 + 0x5c), bVar9 == (bool)cVar1)) ||
       (piVar2 = *(int **)(param_1 + 0x28), piVar2 == (int *)0x0)) goto LAB_00878e58;
    puVar6 = auStack_1c;
  }
  iVar3 = *piVar2;
  uVar8 = FUN_00878bba(puVar6,cVar1);
  (**(code **)(iVar3 + 0x1c))(uVar8);
LAB_00878e58:
  *(bool *)(param_1 + 0x5c) = bVar9;
  return;
}


