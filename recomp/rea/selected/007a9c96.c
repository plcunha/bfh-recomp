// 007a9c96 FUN_007a9c96 [[007a9c96, 007a9cbb]]

float10 __fastcall FUN_007a9c96(int param_1)

{
  float fVar1;
  
  if (*(int *)(param_1 + 0x298) < 1) {
    fVar1 = 0.0;
  }
  else {
    fVar1 = *(float *)(param_1 + 0x294) / (float)*(int *)(param_1 + 0x298);
  }
  return (float10)fVar1;
}


