// 0079f7ca FUN_0079f7ca [[0079f7ca, 0079f7d4]]

int __fastcall FUN_0079f7ca(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0xd4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0xa8) + 0x14))(1);
  }
  return iVar2;
}


