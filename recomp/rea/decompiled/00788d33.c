// 00788d33 FUN_00788d33 [[00788d33, 00788d54]]

void __thiscall FUN_00788d33(int param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  
  iVar2 = FUN_007887e5();
  cVar1 = (**(code **)(*(int *)(iVar2 + 0x68) + 8))(param_2);
  if (cVar1 != '\0') {
    *(uint *)(param_1 + 0x5c) = *(uint *)(param_1 + 0x5c) | 0x20;
  }
  return;
}


