// 006e75d3 FUN_006e75d3 [[006e75d3, 006e7771]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

char __thiscall
FUN_006e75d3(int *param_1,undefined4 param_2,float *param_3,undefined4 param_4,undefined4 param_5,
            undefined4 param_6)

{
  int iVar1;
  float fVar2;
  char cVar3;
  int *piVar4;
  float *pfVar5;
  int iVar6;
  float10 fVar7;
  undefined1 auStack_48 [12];
  undefined4 uStack_3c;
  float fStack_38;
  int *piStack_34;
  float *pfStack_30;
  undefined4 *puStack_2c;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  undefined1 *puStack_10;
  undefined4 uStack_c;
  char cStack_5;
  
  cStack_5 = '\0';
  *(undefined1 *)((int)param_1 + 0xe1) = 0;
  if ((int *)param_1[10] != (int *)0x0) {
    iVar6 = *param_1;
    uStack_c = 0;
    puStack_2c = &uStack_c;
    iVar1 = *(int *)param_1[10];
    pfStack_30 = (float *)(param_1 + 0x1e);
    piStack_34 = param_1 + 0x16;
    fStack_38 = 2.702024e-38;
    uStack_3c = 0x6e7618;
    fVar7 = (float10)FUN_006e59c4();
    puStack_10 = auStack_48;
    fStack_38 = (float)fVar7;
    uStack_3c = 0;
    FUN_004874bd(auStack_48,param_3);
    fVar7 = (float10)(**(code **)(iVar6 + 0xa4))();
    cStack_5 = (**(code **)(iVar1 + 0x20))(param_2,param_3,param_4,param_5,param_6,(float)fVar7);
  }
  puStack_2c = (undefined4 *)param_5;
  pfStack_30 = (float *)0x6e7673;
  piVar4 = (int *)(**(code **)(*_DAT_01199520 + 0x30))();
  if (cStack_5 != '\0') {
    pfStack_30 = (float *)0x6e7680;
    cVar3 = (**(code **)(*piVar4 + 0x68))();
    if (cVar3 != '\0') {
      pfStack_30 = (float *)0x6e7691;
      pfVar5 = (float *)(**(code **)(param_1[-0x65] + 0x60))();
      fStack_18 = pfVar5[1] + param_3[1];
      pfStack_30 = &fStack_1c;
      fStack_14 = pfVar5[2] + param_3[2];
      fStack_1c = *param_3 + *pfVar5;
      piStack_34 = (int *)0x6e76c1;
      (**(code **)(param_1[-0x65] + 100))();
    }
  }
  if (*(float *)(param_1[4] + 0x338) != 0.0) {
    pfStack_30 = (float *)0x6e76d8;
    iVar6 = FUN_008649c7();
    fVar2 = (float)(iVar6 - param_1[0x23]);
    if (iVar6 - param_1[0x23] < 0) {
      fVar2 = fVar2 + _DAT_00d26090;
    }
    if (fVar2 / (float)_DAT_00d43d18 <= *(float *)(param_1[4] + 0x338)) {
      pfStack_30 = (float *)0x6e7732;
      cVar3 = (**(code **)(*_DAT_0116f628 + 0x158))();
      if (cVar3 == '\0') {
        pfStack_30 = (float *)0x6e7746;
        iVar6 = (**(code **)(param_1[-0x65] + 0xd0))();
        if (iVar6 != 0) {
          pfStack_30 = (float *)0x6e7751;
          FUN_006e6e12();
          return cStack_5;
        }
      }
      pfStack_30 = (float *)(param_1 + -0x65);
      piStack_34 = (int *)0x6e7768;
      (**(code **)(*_DAT_0116e390 + 0xa4))();
      return cStack_5;
    }
  }
  if (cStack_5 == '\0') {
    pfStack_30 = (float *)0x0;
    piStack_34 = (int *)0x0;
    fStack_38 = 4.34403e-44;
    uStack_3c = 0x6e7722;
    (**(code **)(param_1[-0x65] + 0x100))();
  }
  return cStack_5;
}


