// 007a7dfb FUN_007a7dfb [[007a7dfb, 007a7f27]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007a7dfb(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  int iVar2;
  float *pfVar3;
  float10 fVar4;
  float10 fVar5;
  float10 fVar6;
  
  if ((*(char *)(param_1 + 0x25c) == '\x01') && (*(char *)(param_1 + 0x25d) == '\0')) {
    pfVar3 = (float *)(param_1 + 0x1b0);
    uVar1 = FUN_0074e89f();
    fVar4 = (float10)FUN_005182d1(uVar1);
    uVar1 = FUN_0074e8a6();
    fVar5 = (float10)FUN_005182d1(uVar1);
    uVar1 = FUN_0074e8ad();
    fVar6 = (float10)FUN_005182d1(uVar1);
    *pfVar3 = (float)fVar4;
    *(float *)(param_1 + 0x1b4) = (float)fVar5;
    *(float *)(param_1 + 0x1b8) = (float)fVar6;
    iVar2 = *(int *)(*(int *)(param_1 + 600) + 0x718);
    if (iVar2 != 0x40) {
      fVar4 = (float10)FUN_005182d1(iVar2);
      *pfVar3 = (float)fVar4;
    }
    fVar4 = (float10)(**(code **)(*(int *)(*(int *)(param_1 + 600) + 0x370) + 0x34))();
    if (fVar4 != (float10)_DAT_00d259c4) {
      FUN_007a7a0a(param_2,pfVar3,param_4);
    }
  }
  else {
    *(undefined4 *)(param_1 + 0x1b0) = 0;
    *(undefined4 *)(param_1 + 0x1b4) = 0;
    *(undefined4 *)(param_1 + 0x1b8) = 0;
  }
  pfVar3 = (float *)(param_1 + 0x1b0);
  if (*(char *)(*(int *)(param_1 + 600) + 0x748) == '\0') {
    param_3 = 3;
    do {
      iVar2 = FUN_0074e8f0();
      if (*(float *)((int)pfVar3 + iVar2 + (-0x1b0 - param_1)) * *pfVar3 < (float)_DAT_00d2b190) {
        *pfVar3 = 0.0;
      }
      pfVar3 = pfVar3 + 1;
      param_3 = param_3 + -1;
    } while (param_3 != 0);
  }
  return;
}


