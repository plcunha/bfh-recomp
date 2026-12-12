// 0072ab4c FUN_0072ab4c [[0072ab4c, 0072aba1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_0072ab4c(int *param_1)

{
  float fVar1;
  float fVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  
  cVar3 = (**(code **)(*param_1 + 0xdc))();
  if ((cVar3 == '\0') && (uVar4 = FUN_008649c7(), (uint)param_1[8] <= uVar4)) {
    return (float10)0;
  }
  iVar5 = FUN_008649c7();
  fVar1 = (float)(param_1[8] - iVar5);
  if (param_1[8] - iVar5 < 0) {
    fVar1 = fVar1 + _DAT_00d26090;
  }
  fVar2 = (float)param_1[9];
  if (param_1[9] < 0) {
    fVar2 = fVar2 + _DAT_00d26090;
  }
  return (float10)(fVar1 / fVar2);
}


