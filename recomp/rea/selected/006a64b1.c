// 006a64b1 FUN_006a64b1 [[006a64b1, 006a65cf]]

float10 __thiscall FUN_006a64b1(int *param_1,int param_2)

{
  int iVar1;
  float10 fVar2;
  float fStack_8;
  
  fStack_8 = 1.0;
  iVar1 = (**(code **)(*param_1 + 0xc))(DAT_00e9958c);
  if (*(int **)(iVar1 + 0x94) != (int *)0x0) {
    fVar2 = (float10)(**(code **)(**(int **)(iVar1 + 0x94) + 0x70))();
    fStack_8 = (float)fVar2;
  }
  if (param_2 == 0) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x244))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else if (param_2 == 1) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x240))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else if (param_2 == 2) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x23c))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else if (param_2 == 3) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x238))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else if (param_2 == 4) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x234))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else if (param_2 == 5) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x248))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else if (param_2 == 6) {
    fVar2 = (float10)(**(code **)(*(int *)param_1[0x6a] + 0x24c))();
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  else {
    fVar2 = (float10)FUN_006a64b1(param_1[0xd8]);
    fVar2 = (float10)(float)(fVar2 * (float10)fStack_8);
  }
  return fVar2;
}


