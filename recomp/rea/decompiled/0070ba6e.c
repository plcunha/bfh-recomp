// 0070ba6e FUN_0070ba6e [[0070ba6e, 0070ba9a]]

float10 __fastcall FUN_0070ba6e(int param_1)

{
  float10 fVar1;
  
  fVar1 = (float10)0;
  if ((fVar1 < (float10)*(float *)(param_1 + 0x5c)) &&
     (fVar1 < (float10)*(float *)(*(int *)(param_1 + 0x58) + 0x70))) {
    fVar1 = (float10)(*(float *)(param_1 + 0x5c) / *(float *)(*(int *)(param_1 + 0x58) + 0x70));
  }
  return fVar1;
}


