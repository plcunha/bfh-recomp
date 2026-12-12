// 006eecd6 FUN_006eecd6 [[006eecd6, 006eed08]]

undefined4 * __thiscall
FUN_006eecd6(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  if (*(int *)(param_1 + 0x30) == 0) {
    *param_2 = 0;
    param_2[1] = 0;
    param_2[2] = 0;
  }
  else {
    (**(code **)(**(int **)(param_1 + 0x30) + 0x98))(param_2,param_3,param_4);
  }
  return param_2;
}


