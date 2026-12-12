// 006aa2b5 FUN_006aa2b5 [[006aa2b5, 006aa2f2]]

float10 __thiscall FUN_006aa2b5(int param_1,float param_2)

{
  int iVar1;
  float10 fVar2;
  
  fVar2 = (float10)FUN_006a64b1(param_2);
  param_2 = (float)fVar2;
  if (*(int *)(param_1 + 0x2a8) == 1) {
    iVar1 = (**(code **)(*(int *)(param_1 + 0x194) + 0x10))();
    if (iVar1 != 0) {
      fVar2 = (float10)FUN_006a8934();
      param_2 = (float)(fVar2 * (float10)param_2);
    }
  }
  return (float10)param_2;
}


