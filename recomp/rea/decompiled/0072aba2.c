// 0072aba2 FUN_0072aba2 [[0072aba2, 0072ac02]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_0072aba2(int *param_1)

{
  float fVar1;
  char cVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  
  cVar2 = (**(code **)(*param_1 + 0xdc))();
  if ((cVar2 == '\0') && (uVar3 = FUN_008649c7(), (uint)param_1[8] <= uVar3)) {
    return 0;
  }
  iVar4 = FUN_008649c7();
  fVar1 = (float)(param_1[8] - iVar4);
  if (param_1[8] - iVar4 < 0) {
    fVar1 = fVar1 + _DAT_00d26090;
  }
  floor((double)(fVar1 / (float)_DAT_00d43d18));
  uVar5 = FUN_008ae610();
  return uVar5;
}


