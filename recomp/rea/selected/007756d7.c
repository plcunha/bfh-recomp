// 007756d7 FUN_007756d7 [[007756d7, 00775717]]

void __fastcall FUN_007756d7(int param_1)

{
  float10 fVar1;
  float10 fVar2;
  
  if (*(char *)(param_1 + 0x24) != '\0') {
    fVar1 = (float10)FUN_00864982();
    fVar2 = (float10)(**(code **)(*(int *)(*(int *)(param_1 + 0x20) + 0x24) + 0x14))();
    if (fVar2 + (float10)*(float *)(param_1 + 0x28) < (float10)(float)fVar1) {
      (**(code **)(*(int *)(param_1 + 0x18) + 0x14))();
    }
  }
  return;
}


