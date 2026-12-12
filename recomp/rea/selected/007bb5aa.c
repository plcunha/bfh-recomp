// 007bb5aa FUN_007bb5aa [[007bb5aa, 007bb5fe]]

float * __fastcall FUN_007bb5aa(int param_1)

{
  undefined4 uVar1;
  float10 fVar2;
  
  if (*(int *)(param_1 + 0x20) == 0) {
    *(undefined1 *)(param_1 + 0xa0) = 1;
    fVar2 = (float10)(**(code **)(*DAT_011d6a34 + 0x1c))();
    *(float *)(param_1 + 0xa4) = (float)fVar2;
    return (float *)(param_1 + 0xa4);
  }
  if (*(int *)(param_1 + 0x20) == 1) {
    uVar1 = **(undefined4 **)(param_1 + 0x24);
    *(undefined1 *)(param_1 + 0xa0) = 0;
    (**(code **)(*DAT_011d6a34 + 0x18))(uVar1);
  }
  return (float *)0x0;
}


