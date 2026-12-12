// 00712589 FUN_00712589 [[00712589, 007127de]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_00712589(int param_1)

{
  float fVar1;
  float fVar2;
  float fVar3;
  uint uVar4;
  int iVar5;
  undefined4 uVar6;
  float *pfVar7;
  float10 fVar8;
  undefined1 auStack_64 [32];
  float fStack_44;
  float fStack_40;
  float fStack_3c;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((0.0 < *(float *)(*(int *)(param_1 + 100) + 0x10)) && (*(int *)(param_1 + 0x5c) != 0)) {
    uVar4 = FUN_008649c7();
    if (*(uint *)(param_1 + 0x5c) < uVar4) {
      uVar4 = FUN_008649c7();
      if (*(uint *)(param_1 + 0x60) < uVar4) {
        uVar6 = (**(code **)(**(int **)(param_1 + -4) + 0xe4))();
        FUN_00473d18(uVar6);
        FUN_004128d2(param_1 + 0x50);
        (**(code **)(**(int **)(param_1 + -4) + 0xe8))(auStack_64);
        *(undefined4 *)(param_1 + 0x5c) = 0;
        *(undefined4 *)(param_1 + 0x60) = 0;
        return;
      }
      iVar5 = FUN_008649c7();
      fStack_c = (float)(*(int *)(param_1 + 0x60) - iVar5);
      fStack_8 = (float)(int)fStack_c / (float)_DAT_00d43d18;
      uVar6 = (**(code **)(**(int **)(param_1 + -4) + 0xe4))();
      FUN_00473d18(uVar6);
      fVar1 = *(float *)(*(int *)(param_1 + 100) + 0x18);
      fVar2 = (float)_DAT_00d78bc8;
      fVar3 = (float)_DAT_00e0d4c8;
      fStack_c = fStack_8 / *(float *)(*(int *)(param_1 + 100) + 0x20);
      pfVar7 = &fStack_24;
      fStack_18 = fStack_44 * fVar1 * fVar2 * fVar3 * fStack_c;
      fStack_14 = fStack_40 * fVar1 * fVar2 * fVar3 * fStack_c;
      fStack_10 = fVar3 * fVar2 * fStack_3c * fVar1 * fStack_c;
      fStack_24 = *(float *)(param_1 + 0x50) + fStack_18;
      fStack_20 = *(float *)(param_1 + 0x54) + fStack_14;
      fStack_1c = *(float *)(param_1 + 0x58) + fStack_10;
    }
    else {
      iVar5 = FUN_008649c7();
      fStack_c = (float)(*(int *)(param_1 + 0x5c) - iVar5) / (float)_DAT_00d43d18;
      uVar6 = (**(code **)(**(int **)(param_1 + -4) + 0xe4))();
      FUN_00473d18(uVar6);
      iVar5 = *(int *)(param_1 + 100);
      fStack_c = (*(float *)(iVar5 + 0x1c) * (float)_DAT_00d2b030 + fStack_c) *
                 *(float *)(iVar5 + 0x10);
      fVar8 = (float10)_CIsin();
      fStack_c = (float)fVar8;
      pfVar7 = &fStack_18;
      fStack_8 = *(float *)(iVar5 + 0x18);
      fVar1 = (float)_DAT_00d78bc8;
      fVar2 = (float)_DAT_00e0d4c8;
      fStack_24 = fStack_44 * fStack_8 * fVar1 * fVar2 * fStack_c;
      fStack_20 = fStack_40 * fStack_8 * fVar1 * fVar2 * fStack_c;
      fStack_1c = fVar2 * fVar1 * fStack_3c * fStack_8 * fStack_c;
      fStack_18 = *(float *)(param_1 + 0x50) + fStack_24;
      fStack_14 = *(float *)(param_1 + 0x54) + fStack_20;
      fStack_10 = *(float *)(param_1 + 0x58) + fStack_1c;
    }
    FUN_004128d2(pfVar7);
    (**(code **)(**(int **)(param_1 + -4) + 0xe8))(auStack_64);
  }
  return;
}


