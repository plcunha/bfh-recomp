// 00788178 FUN_00788178 [[00788178, 00788198]]

float10 FUN_00788178(undefined4 param_1,float param_2)

{
  int iVar1;
  
  iVar1 = FUN_0078814e(param_1);
  if (iVar1 != 0) {
    param_2 = *(float *)(iVar1 + 8);
  }
  return (float10)param_2;
}


