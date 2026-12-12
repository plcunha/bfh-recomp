// 00788b1f FUN_00788b1f [[00788b1f, 00788b45]]

void FUN_00788b1f(char param_1)

{
  int iVar1;
  
  iVar1 = FUN_007887e5();
  if (param_1 != *(char *)(iVar1 + 0x204)) {
    iVar1 = FUN_007887e5();
    *(char *)(iVar1 + 0x204) = param_1;
  }
  return;
}


