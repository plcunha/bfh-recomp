// 0079f7a9 FUN_0079f7a9 [[0079f7a9, 0079f7b3]]

int __fastcall FUN_0079f7a9(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 8);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x174) + 0x14))(1);
  }
  return iVar2;
}


