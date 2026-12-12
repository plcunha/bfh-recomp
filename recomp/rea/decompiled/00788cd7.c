// 00788cd7 FUN_00788cd7 [[00788cd7, 00788cf6]]

undefined4 FUN_00788cd7(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = FUN_007887e5();
  iVar1 = iVar1 + 0x6c + param_1 * 0x70;
  if (*(char *)(iVar1 + 100) == '\0') {
    uVar2 = *(undefined4 *)(iVar1 + 0x60);
  }
  else {
    uVar2 = 0;
  }
  return uVar2;
}


