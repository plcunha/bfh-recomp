// 0072bf86 FUN_0072bf86 [[0072bf86, 0072c0f6]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __thiscall FUN_0072bf86(int *param_1,float param_2,undefined4 param_3)

{
  float10 fVar1;
  float fVar2;
  float fVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  int *piVar7;
  undefined4 uVar8;
  int iStack_10;
  float fStack_c;
  float fStack_8;
  
  fStack_c = param_2;
  fStack_8 = (float)param_1[0xd];
  cVar4 = (**(code **)(*param_1 + 0x9c))();
  if (cVar4 == '\0') {
    return (float10)param_2;
  }
  uVar5 = FUN_008649c7();
  if (param_1[0xc] + 0x1eU < uVar5) {
    fStack_8 = 0.0;
  }
  iVar6 = FUN_0072aaed();
  fVar2 = (float)iVar6;
  if (iVar6 < 0) {
    fVar2 = fVar2 + _DAT_00d26090;
  }
  iStack_10 = 0;
  fVar2 = param_2 * (float)_DAT_00d70798 * fVar2;
  fStack_8 = (fVar2 - (float)_DAT_00d2b190) + fStack_8;
  if (1.0 < fStack_8) {
    iStack_10 = FUN_008ae610();
    fStack_8 = fStack_8 - (float)iStack_10;
    if (iStack_10 != 0) {
      iVar6 = FUN_0072bc1e(iStack_10,param_3,0,0);
      fStack_c = (float)iVar6;
      if (iVar6 < 0) {
        fStack_c = fStack_c + _DAT_00d26090;
      }
    }
  }
  if (fStack_8 <= (float)param_1[0xd]) {
    fVar3 = (float)iStack_10;
    if (iStack_10 < 0) {
      fVar3 = fVar3 + _DAT_00d26090;
    }
    if (fVar3 <= fStack_c) goto LAB_0072c078;
  }
  fStack_c = 0.0;
LAB_0072c078:
  fVar1 = (float10)0;
  if ((char)param_3 == '\0') {
    if (((fVar1 < (float10)fVar2) &&
        (piVar7 = (int *)(**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x84))(0),
        piVar7 != (int *)0x0)) && (cVar4 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar4 != '\0'))
    {
      iVar6 = *piVar7;
      uVar8 = FUN_008649c7(0);
      (**(code **)(iVar6 + 0x294))(uVar8);
    }
    param_1[0xd] = (int)fStack_8;
    if (0.0 < fVar2) {
      iVar6 = FUN_008649c7();
      param_1[0xc] = iVar6;
    }
  }
  else if (fVar1 < (float10)fVar2) {
    return fVar1;
  }
  return (float10)fStack_c;
}


