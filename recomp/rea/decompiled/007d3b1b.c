// 007d3b1b FUN_007d3b1b [[007d3b1b, 007d3bdd]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __fastcall FUN_007d3b1b(int param_1)

{
  float fVar1;
  float fVar2;
  code *pcVar3;
  float fVar4;
  float fVar5;
  char cVar6;
  int iVar7;
  float *pfVar8;
  
  if (*(char *)(param_1 + 0x235) == '\0') {
    cVar6 = (**(code **)(**(int **)(param_1 + 0x10) + 0xc4))(1);
    if (cVar6 == '\0') {
      pcVar3 = (code *)swi(3);
      iVar7 = (*pcVar3)();
      return iVar7;
    }
    (**(code **)(**(int **)(*(int *)(param_1 + 0x10) + 0x48) + 0x54))(1);
    pfVar8 = (float *)FUN_00658d0e();
    fVar1 = *pfVar8;
    iVar7 = FUN_00658d0e();
    fVar2 = *(float *)(iVar7 + 4);
    iVar7 = FUN_00658d0e();
    fVar1 = fVar1 * fVar1;
    fVar2 = fVar2 * fVar2;
    fVar4 = *(float *)(iVar7 + 8) * *(float *)(iVar7 + 8);
    fVar5 = (float)_DAT_00d72550;
    *(float *)(param_1 + 0x238) = fVar5 / (fVar4 + fVar2);
    *(float *)(param_1 + 0x23c) = fVar5 / (fVar4 + fVar1);
    *(float *)(param_1 + 0x240) = fVar5 / (fVar2 + fVar1);
    *(undefined1 *)(param_1 + 0x235) = 1;
  }
  return param_1 + 0x238;
}


