// 007a9fce FUN_007a9fce [[007a9fce, 007aa034]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __thiscall FUN_007a9fce(int param_1,int param_2)

{
  char cVar1;
  float10 fVar2;
  
  cVar1 = (**(code **)(*(int *)(*(int *)(param_1 + 600) + 0x370) + 0x14))();
  if (cVar1 < '\0') {
    if (param_2 == 0) {
      fVar2 = (float10)FUN_007640ff(1);
      fVar2 = (float10)(float)(fVar2 * (float10)_DAT_00df4ee0);
    }
    else {
      fVar2 = (float10)FUN_007640ff(param_2);
    }
  }
  else {
    if (param_2 < 2) {
      param_2 = 1;
    }
    else if (5 < param_2) {
      param_2 = 5;
    }
    fVar2 = (float10)*(float *)(param_2 * 4 + 0x112a974);
  }
  return fVar2;
}


