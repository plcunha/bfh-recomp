// 0070beec FUN_0070beec [[0070beec, 0070bf28]]

void __fastcall FUN_0070beec(int param_1)

{
  int iVar1;
  float10 fVar2;
  float10 fVar3;
  
  iVar1 = *(int *)(param_1 + 0x68);
  if (*(char *)(iVar1 + 0x79) != '\0') {
    fVar2 = (float10)(**(code **)(*(int *)(param_1 + 0x10) + 0x28))();
    fVar3 = (float10)*(float *)(iVar1 + 0x6c);
    if ((NAN(fVar3) || NAN(fVar2)) || fVar3 < fVar2 == (fVar3 == fVar2)) {
      return;
    }
    FUN_0070be8c(*(undefined4 *)(iVar1 + 0x6c));
  }
  FUN_0072bacd();
  return;
}


