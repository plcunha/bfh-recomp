// 007a2287 FUN_007a2287 [[007a2287, 007a22dc]]

undefined4 * __thiscall
FUN_007a2287(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 *param_4,
            undefined4 param_5,undefined4 param_6,undefined4 param_7,undefined4 param_8,
            undefined4 param_9)

{
  FUN_007a2195(param_2,param_3,param_8);
  param_1[9] = param_5;
  param_1[10] = param_9;
  param_1[0xc] = param_7;
  param_1[0xb] = param_6;
  *param_1 = &UNK_00e43360;
  param_1[6] = *param_4;
  param_1[7] = param_4[1];
  param_1[8] = param_4[2];
  return param_1;
}


