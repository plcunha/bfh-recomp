// 007a9d31 FUN_007a9d31 [[007a9d31, 007a9e45]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007a9d31(int param_1,float param_2)

{
  char cVar1;
  float10 fVar2;
  
  if (((param_2 < *(float *)(param_1 + 0x26c)) && (0.0 < *(float *)(param_1 + 0x26c))) ||
     ((*(float *)(param_1 + 0x26c) < param_2 && (*(float *)(param_1 + 0x26c) < 0.0)))) {
    param_2 = *_DAT_011d5d80;
    if (*(char *)(param_1 + 0x284) == '\x01') {
      *(float *)(param_1 + 0x26c) = *(float *)(param_1 + 0x26c) * (float)_DAT_00d72548;
    }
    cVar1 = (**(code **)(*(int *)(*(int *)(param_1 + 600) + 0x370) + 0x14))();
    if ((-1 < cVar1) &&
       (cVar1 = FUN_0050e6a1(*(undefined4 *)(param_1 + 0x2b8),0x3f800000), cVar1 == '\0')) {
      fVar2 = (float10)_CIpow();
      *(float *)(param_1 + 0x26c) = (float)fVar2 * *(float *)(param_1 + 0x26c);
    }
    if (ABS(*(float *)(param_1 + 0x1b8)) < (float)_DAT_00d78bc8) {
      param_2 = *_DAT_011d5d78;
    }
    *(float *)(param_1 + 0x26c) = *(float *)(param_1 + 0x26c) * param_2;
  }
  return;
}


