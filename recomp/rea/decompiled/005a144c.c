// 005a144c FUN_005a144c [[005a144c, 005a1453]]

int __fastcall FUN_005a144c(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x14) = *(int *)(param_1 + 0x14) + -1;
  iVar1 = *(int *)(param_1 + 0x14);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -0x40) + 0x10))(1);
  }
  return iVar1;
}


