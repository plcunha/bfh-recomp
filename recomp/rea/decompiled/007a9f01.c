// 007a9f01 FUN_007a9f01 [[007a9f01, 007a9fcd]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_007a9f01(int param_1)

{
  float fVar1;
  char cVar2;
  float10 fVar3;
  float10 fVar4;
  
  cVar2 = (**(code **)(*(int *)(*(int *)(param_1 + 600) + 0x370) + 0x14))();
  if (cVar2 < '\0') {
    if (*(int *)(param_1 + 0x290) < 1) {
      fVar3 = (float10)FUN_0050104d(0,*(undefined4 *)(param_1 + 0x1b8));
    }
    else {
      fVar3 = (float10)FUN_004873c3(0,*(undefined4 *)(param_1 + 0x1b8));
    }
    if ((double)*(byte *)(*(int *)(param_1 + 600) + 0x76c) == _DAT_00d2b190) {
      fVar4 = (float10)FUN_00764144(*(undefined4 *)(param_1 + 0x26c));
      fVar3 = (float10)(float)(fVar4 * (float10)(float)fVar3);
    }
    else {
      fVar1 = *(float *)(param_1 + 0x28c);
      fVar4 = (float10)FUN_00764144(*(undefined4 *)(param_1 + 0x26c));
      fVar3 = (float10)(float)((float10)fVar1 * (float10)(float)fVar3 * fVar4);
    }
  }
  else {
    fVar3 = (float10)*(float *)(*(int *)(param_1 + 600) + 0x52c);
  }
  return fVar3;
}


