// 00712f67 FUN_00712f67 [[00712f67, 0071332d]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00712f67(int param_1)

{
  float fVar1;
  float fVar2;
  undefined4 uVar3;
  float fVar4;
  char cVar5;
  int iVar6;
  int iVar7;
  int *piVar8;
  ushort uVar9;
  float10 fVar10;
  float10 fVar11;
  float10 fVar12;
  float10 fVar13;
  char in_stack_0000011c;
  char in_stack_00000120;
  float fStack_c;
  float fStack_8;
  
  *(undefined1 *)(param_1 + 0x14) = 1;
  iVar6 = FUN_0091caa0();
  if (((iVar6 == 0) || (*(int **)(iVar6 + 0x24) == (int *)0x0)) ||
     (iVar7 = (**(code **)(**(int **)(iVar6 + 0x24) + 0x10))(), iVar7 != _DAT_00e99668))
  goto LAB_00713284;
  fVar10 = (float10)FUN_005182d1(0);
  fVar11 = (float10)FUN_005182d1(4);
  fVar12 = (float10)FUN_005182d1(5);
  fStack_8 = 0.0;
  fStack_c = 0.0;
  fVar13 = (float10)FUN_005182d1(3);
  fVar2 = _DAT_00d7277c;
  if (_DAT_00d7277c < (float)ABS(fVar13)) {
    fStack_8 = *(float *)(*(int *)(param_1 + 0x48) + 0x34) + 0.0;
  }
  if (_DAT_00d7277c < ABS((float)fVar10)) {
    fStack_8 = *(float *)(*(int *)(param_1 + 0x48) + 0x38) + fStack_8;
  }
  iVar7 = *(int *)(param_1 + 0x48);
  if (fStack_8 == 0.0) {
    fVar1 = *(float *)(param_1 + 0x28) - *(float *)(iVar7 + 0x3c);
    *(float *)(param_1 + 0x28) = fVar1;
    if (fVar1 < 0.0) {
      *(undefined4 *)(param_1 + 0x28) = 0;
    }
  }
  else if (*(float *)(iVar7 + 0x40) <= *(float *)(param_1 + 0x28)) {
    fVar4 = *(float *)(param_1 + 0x28) - *(float *)(iVar7 + 0x3c);
    *(float *)(param_1 + 0x28) = fVar4;
    fVar1 = *(float *)(iVar7 + 0x40);
    if (fVar4 < fVar1) goto LAB_0071307b;
  }
  else {
    fStack_8 = *(float *)(param_1 + 0x28) + fStack_8;
    *(float *)(param_1 + 0x28) = fStack_8;
    fVar1 = *(float *)(iVar7 + 0x40);
    if (fVar1 < fStack_8) {
LAB_0071307b:
      *(float *)(param_1 + 0x28) = fVar1;
    }
  }
  if (fVar2 < ABS((float)fVar12)) {
    fStack_c = *(float *)(iVar7 + 0x24) * ABS((float)fVar12) + 0.0;
  }
  if (fVar2 < ABS((float)fVar11)) {
    fStack_c = *(float *)(iVar7 + 0x28) * ABS((float)fVar11) + fStack_c;
  }
  if (fStack_c == 0.0) {
    fVar2 = *(float *)(param_1 + 0x24) - *(float *)(iVar7 + 0x2c);
    *(float *)(param_1 + 0x24) = fVar2;
    uVar9 = (ushort)(0.0 < fVar2) << 8 | (ushort)(fVar2 == 0.0) << 0xe;
LAB_00713130:
    if (uVar9 == 0) {
      *(undefined4 *)(param_1 + 0x24) = 0;
    }
  }
  else if (*(float *)(iVar7 + 0x30) <= *(float *)(param_1 + 0x24)) {
    fVar1 = *(float *)(param_1 + 0x24) - *(float *)(iVar7 + 0x2c);
    *(float *)(param_1 + 0x24) = fVar1;
    fVar2 = *(float *)(iVar7 + 0x30);
    if (fVar1 < fVar2) goto LAB_0071315a;
  }
  else {
    fVar1 = (fStack_c - *(float *)(iVar7 + 0x2c)) + *(float *)(param_1 + 0x24);
    *(float *)(param_1 + 0x24) = fVar1;
    fVar2 = *(float *)(iVar7 + 0x30);
    if (fVar1 <= fVar2) {
      uVar9 = (ushort)(0.0 < fVar1) << 8 | (ushort)(fVar1 == 0.0) << 0xe;
      goto LAB_00713130;
    }
LAB_0071315a:
    *(float *)(param_1 + 0x24) = fVar2;
  }
  if ((in_stack_0000011c == '\0') || (fVar2 = *(float *)(iVar7 + 0x44) + 0.0, fVar2 == 0.0)) {
    fVar2 = *(float *)(param_1 + 0x2c) - *(float *)(iVar7 + 0x48);
    *(float *)(param_1 + 0x2c) = fVar2;
    uVar9 = (ushort)(0.0 < fVar2) << 8 | (ushort)(fVar2 == 0.0) << 0xe;
LAB_007131ef:
    if (uVar9 == 0) {
      *(undefined4 *)(param_1 + 0x2c) = 0;
    }
  }
  else {
    if (*(float *)(iVar7 + 0x4c) <= *(float *)(param_1 + 0x2c)) {
      fVar1 = *(float *)(param_1 + 0x2c) - *(float *)(iVar7 + 0x48);
      *(float *)(param_1 + 0x2c) = fVar1;
      fVar2 = *(float *)(iVar7 + 0x4c);
      if (fVar2 <= fVar1) goto LAB_00713226;
    }
    else {
      fVar1 = (fVar2 - *(float *)(iVar7 + 0x48)) + *(float *)(param_1 + 0x2c);
      *(float *)(param_1 + 0x2c) = fVar1;
      fVar2 = *(float *)(iVar7 + 0x4c);
      if (fVar1 <= fVar2) {
        uVar9 = (ushort)(0.0 < fVar1) << 8 | (ushort)(fVar1 == 0.0) << 0xe;
        goto LAB_007131ef;
      }
    }
    *(float *)(param_1 + 0x2c) = fVar2;
  }
LAB_00713226:
  iVar7 = (**(code **)(*(int *)(iVar6 + 0x19c) + 0x40))();
  if ((*(int *)(iVar6 + 0x34) == 0) && (*(char *)(*(int *)(iVar6 + 0x50) + 0xf9) == '\0')) {
    iVar7 = 0;
  }
  if (iVar7 == 0) {
LAB_00713250:
    uVar3 = *(undefined4 *)(*(int *)(param_1 + 0x48) + 0x50);
LAB_00713256:
    *(undefined4 *)(param_1 + 0x30) = uVar3;
  }
  else {
    if (iVar7 == 1) {
      uVar3 = *(undefined4 *)(*(int *)(param_1 + 0x48) + 0x54);
      goto LAB_00713256;
    }
    if (iVar7 == 2) {
      uVar3 = *(undefined4 *)(*(int *)(param_1 + 0x48) + 0x58);
      goto LAB_00713256;
    }
    if (iVar7 == 3) goto LAB_00713250;
  }
  if (*(char *)(param_1 + 0x3c) == '\0') {
    uVar3 = 0x3f800000;
    *(undefined4 *)(param_1 + 0x34) = 0x3f800000;
  }
  else {
    *(undefined4 *)(param_1 + 0x34) = *(undefined4 *)(*(int *)(param_1 + 0x48) + 0x5c);
    uVar3 = *(undefined4 *)(*(int *)(param_1 + 0x48) + 0x60);
  }
  *(undefined4 *)(param_1 + 0x38) = uVar3;
LAB_00713284:
  if (in_stack_00000120 == '\0') {
    iVar6 = *(int *)(param_1 + 0x48);
    fVar2 = *(float *)(param_1 + 8) - *(float *)(iVar6 + 0xc);
    *(float *)(param_1 + 8) = fVar2;
    if (((0.0 < *(float *)(iVar6 + 8)) && (fVar2 < 0.0)) ||
       ((*(float *)(iVar6 + 8) < 0.0 && (0.0 < fVar2)))) {
      *(undefined4 *)(param_1 + 8) = 0;
    }
  }
  *(float *)(param_1 + 4) =
       (*(float *)(*(int *)(param_1 + 0x48) + 0x14) * *(float *)(param_1 + 0x38) +
        *(float *)(param_1 + 8) + *(float *)(param_1 + 0x28) + *(float *)(param_1 + 0x24) +
       *(float *)(param_1 + 0x2c)) * *(float *)(param_1 + 0x30) * *(float *)(param_1 + 0x34);
  if (((*(int *)(param_1 + -4) != 0) &&
      (piVar8 = (int *)(**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x84))(0),
      piVar8 != (int *)0x0)) && (cVar5 = (**(code **)(*piVar8 + 0x70))(), cVar5 != '\0')) {
    *(float *)(param_1 + 4) = *(float *)(param_1 + 0x44) + *(float *)(param_1 + 4);
  }
  return;
}


