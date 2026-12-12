// 0074e3f6 FUN_0074e3f6 [[0074e3f6, 0074e400]]

int __fastcall FUN_0074e3f6(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x1b4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0xa8) + 0x14))(1);
  }
  return iVar2;
}


