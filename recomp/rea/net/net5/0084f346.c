// 0084f346 FUN_0084f346 [[0084f346, 0084f369]]

uint __fastcall FUN_0084f346(int *param_1)

{
  uint in_EAX;
  uint uVar1;
  
  if (*param_1 == 0) {
    return in_EAX & 0xffffff00;
  }
  *(undefined4 *)(param_1[2] * 0x18 + param_1[3]) = 0;
  uVar1 = param_1[2] + 1U & param_1[6];
  *param_1 = *param_1 + -1;
  param_1[2] = uVar1;
  return CONCAT31((int3)(uVar1 >> 8),1);
}


