// 0065b2c6 FUN_0065b2c6 [[0065b2c6, 0065b2d0]]

int __fastcall FUN_0065b2c6(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0xa8) + 0x14))(1);
  }
  return iVar2;
}


