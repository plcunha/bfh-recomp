// 007a194e FUN_007a194e [[007a194e, 007a19a5]]

void __thiscall FUN_007a194e(int *param_1,float param_2)

{
  float fVar1;
  
  fVar1 = (float)param_1[3];
  if (!NAN(fVar1) && 0.0 < fVar1 != (fVar1 == 0.0)) {
    param_1[3] = (int)((float)param_1[3] - param_2);
  }
  fVar1 = (float)param_1[2];
  param_1[2] = (int)(fVar1 - param_2);
  if (((float)param_1[1] <= 0.0) || (0.0 <= fVar1 - param_2)) {
    if (0.0 <= (float)param_1[1]) {
      return;
    }
  }
  else {
    param_1[2] = param_1[1];
  }
  (**(code **)(*param_1 + 0xc))();
  return;
}


