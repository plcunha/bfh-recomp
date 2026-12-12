// 0084f17f FUN_0084f17f [[0084f17f, 0084f1b1]]

undefined4 __fastcall FUN_0084f17f(int *param_1)

{
  uint uVar1;
  
  if (*param_1 == 0) {
    return 0;
  }
  *(undefined4 *)(param_1[2] * 0x18 + param_1[3]) = 0;
  *(undefined4 *)(param_1[2] * 0x18 + 8 + param_1[3]) = 0;
  uVar1 = param_1[2] + 1U & param_1[6];
  *param_1 = *param_1 + -1;
  param_1[2] = uVar1;
  return CONCAT31((int3)(uVar1 >> 8),1);
}


