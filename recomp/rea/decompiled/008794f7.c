// 008794f7 FUN_008794f7 [[008794f7, 00879628]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __thiscall FUN_008794f7(int param_1,char param_2)

{
  float fVar1;
  float fVar2;
  float fVar3;
  float fVar4;
  float fVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  float10 fVar9;
  float fStack_c;
  
  iVar8 = *(int *)(*(int *)(param_1 + 0x6c) + 0x290);
  if (iVar8 < 1) {
    iVar8 = 1;
  }
  iVar6 = *(int *)(param_1 + 0x90);
  if (iVar8 == iVar6) {
    *(float *)(param_1 + 0x8c) = *(float *)(param_1 + 0x8c) - (float)_DAT_00d784c8;
  }
  else {
    iVar7 = *(int *)(param_1 + 4);
    fVar4 = (float)_DAT_00dce540;
    fVar1 = *(float *)(iVar7 + 0x18);
    fVar2 = *(float *)(iVar7 + 0x14);
    fVar3 = *(float *)(iVar7 + 0x14);
    *(int *)(param_1 + 0x90) = iVar8;
    *(float *)(param_1 + 0x8c) = (fVar1 - fVar2) * ((float)(iVar8 + -1) / fVar4) + fVar3;
    FUN_00879140();
  }
  fVar2 = 0.0;
  fStack_c = 0.0;
  fVar1 = *(float *)(param_1 + 0x8c);
  if (!NAN(fVar1) && 0.0 < fVar1 != (fVar1 == 0.0)) {
    iVar7 = *(int *)(param_1 + 4);
    fVar1 = *(float *)(iVar7 + 0x10);
    fVar3 = *(float *)(iVar7 + 0xc);
    fVar4 = *(float *)(iVar7 + 0xc);
    fVar5 = *(float *)(param_1 + 0x8c);
    if (iVar8 < iVar6) {
      fVar2 = (float)_DAT_00d2b030;
    }
    else if (param_2 != '\0') {
      fVar2 = 1.0;
    }
    (**(code **)(*_DAT_011df2c0 + 0x18))();
    _CIfmod();
    fVar9 = (float10)_CIsin();
    fStack_c = (float)fVar9 * ((fVar1 - fVar3) * (float)iVar8 + fVar4) * fVar5 * fVar2;
  }
  return (float10)fStack_c;
}


