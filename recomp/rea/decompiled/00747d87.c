// 00747d87 FUN_00747d87 [[00747d87, 00747e01]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00747d87(int param_1,float param_2)

{
  int iVar1;
  float10 fVar2;
  
  if (*(float *)(param_1 + 0x1b0) <= 0.0) {
    iVar1 = *(int *)(param_1 + -0x234);
    *(undefined4 *)(param_1 + 0x1f0) = *(undefined4 *)(iVar1 + 0x72c);
    *(float *)(param_1 + 500) = param_2;
    *(undefined4 *)(param_1 + 0x1b0) = *(undefined4 *)(iVar1 + 0x73c);
    if ((*(float *)(iVar1 + 0x6a0) != 0.0) && (*(float *)(param_1 + 0x188) < param_2)) {
      *(float *)(param_1 + 0x188) = param_2;
      fVar2 = (float10)(**(code **)(*_DAT_011df2c0 + 0x14))();
      *(double *)(param_1 + 400) = (double)fVar2;
    }
  }
  return;
}


