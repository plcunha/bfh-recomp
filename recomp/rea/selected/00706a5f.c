// 00706a5f FUN_00706a5f [[00706a5f, 00706a97]]

undefined4 __thiscall FUN_00706a5f(int *param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  
  iVar2 = (**(code **)(*param_1 + 0xdc))();
  if (((iVar2 < 2) || (*(char *)(param_1[0x62] + 0xec) != '\0')) &&
     (cVar1 = FUN_007276ff(param_2), cVar1 == '\0')) {
    return 0;
  }
  return 1;
}


