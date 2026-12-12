// 0079f7f6 FUN_0079f7f6 [[0079f7f6, 0079f800]]

int __fastcall FUN_0079f7f6(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0xc);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x170) + 0x14))(1);
  }
  return iVar2;
}


