// 0070ba3d FUN_0070ba3d [[0070ba3d, 0070ba6d]]

void __thiscall FUN_0070ba3d(int param_1,float param_2)

{
  float fVar1;
  float10 fVar2;
  
  fVar1 = *(float *)(*(int *)(param_1 + 0x58) + 0x74);
  fVar2 = (float10)FUN_00864982();
  *(float *)(param_1 + 100) = (float)fVar2 - (fVar1 - param_2 * fVar1);
  return;
}


