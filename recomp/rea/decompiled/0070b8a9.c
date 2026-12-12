// 0070b8a9 FUN_0070b8a9 [[0070b8a9, 0070b96e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0070b8a9(int param_1,float param_2,undefined4 param_3)

{
  float fVar1;
  float fVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  
  FUN_0072b0e8(param_2,param_3);
  fVar1 = *(float *)(param_1 + 0x5c);
  fVar2 = _DAT_00d2b170;
  if (!NAN(fVar1) && 0.0 < fVar1 != (fVar1 == 0.0)) {
    fVar2 = *(float *)(param_1 + 0x5c) - param_2;
  }
  *(float *)(param_1 + 0x5c) = fVar2;
  *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(param_1 + 0x5c);
  if ((*(float *)(param_1 + 0x5c) < 0.0) && (0.0 < *(float *)(*(int *)(param_1 + 0x58) + 0x70))) {
    if ((*(int *)(param_1 + -4) != 0) &&
       ((iVar3 = *(int *)(*(int *)(param_1 + -4) + 0x34), iVar3 != 0 &&
        (iVar3 = (**(code **)(**(int **)(iVar3 + 0x24) + 0x10))(), iVar3 == _DAT_00e99668)))) {
      iVar3 = *(int *)(param_1 + -4);
      iVar4 = (**(code **)(*(int *)(*(int *)(iVar3 + 0x34) + 0x194) + 0x7c))(0);
      if (iVar4 == iVar3) {
        iVar3 = *(int *)(iVar3 + 0x1c4);
        uVar5 = FUN_006a62f1(0);
        (**(code **)(iVar3 + 0xfc))(uVar5);
        return;
      }
    }
    (**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x100))();
  }
  return;
}


