// 007d3a6b FUN_007d3a6b [[007d3a6b, 007d3b10]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __fastcall FUN_007d3a6b(int *param_1)

{
  int *piVar1;
  int *piVar2;
  int iVar3;
  uint uVar4;
  float *pfVar5;
  
  if (param_1[0x91] < 0) {
    param_1[0x91] = 0;
    piVar1 = (int *)(**(code **)(*param_1 + 0x28))();
    piVar2 = (int *)FUN_0091cb47();
    if ((piVar2 == piVar1) && (iVar3 = (**(code **)(*piVar1 + 0xc))(_DAT_00e9982c), iVar3 == 0)) {
      uVar4 = (**(code **)(*(int *)param_1[4] + 0xc4))(1);
      if ((char)uVar4 == '\0') {
        return uVar4;
      }
      (**(code **)(**(int **)(param_1[4] + 0x48) + 0x54))(1);
      pfVar5 = (float *)FUN_00658d0e();
      if (((*pfVar5 < *_DAT_0112e3f4) && (pfVar5[1] < *_DAT_0112e3f4)) &&
         (pfVar5[2] < *_DAT_0112e3f4)) {
        param_1[0x91] = 1;
      }
    }
  }
  return (uint)(0 < param_1[0x91]);
}


