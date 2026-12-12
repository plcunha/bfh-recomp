// 00788acb FUN_00788acb [[00788acb, 00788af7]]

void __thiscall FUN_00788acb(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = FUN_007887e5();
  if (*(char *)(iVar1 + 0x1f8) == '\0') {
    FUN_0078dbcd(param_2,param_3);
    *(uint *)(param_1 + 0x5c) = *(uint *)(param_1 + 0x5c) | 0x200;
  }
  return;
}


