// 0070baf6 FUN_0070baf6 [[0070baf6, 0070bb3e]]

void __fastcall FUN_0070baf6(int param_1)

{
  float10 fVar1;
  float fVar2;
  
  if (0.0 < *(float *)(param_1 + 100)) {
    fVar1 = (float10)FUN_00864982();
    fVar2 = (*(float *)(*(int *)(param_1 + 0x58) + 0x74) -
            (float)(fVar1 - (float10)*(float *)(param_1 + 100))) /
            *(float *)(*(int *)(param_1 + 0x58) + 0x74);
    fVar1 = (float10)FUN_0072ac03(fVar2);
    FUN_004873c3((float)fVar1,fVar2);
  }
  return;
}


