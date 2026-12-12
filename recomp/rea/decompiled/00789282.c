// 00789282 FUN_00789282 [[00789282, 007892d6]]

undefined4 FUN_00789282(int param_1)

{
  int iVar1;
  int iVar2;
  
  iVar1 = FUN_007887e5();
  iVar1 = iVar1 + 0x6c + param_1 * 0x70;
  if ((*(int *)(iVar1 + 0x10) == 0) || (*(int *)(iVar1 + 0x10) == *(int *)(iVar1 + 8))) {
    iVar1 = iVar1 + 0x14;
    iVar2 = 6;
    do {
      FUN_00452620(iVar1);
      iVar1 = iVar1 + 0xc;
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
  }
  else {
    param_1 = 0;
    iVar1 = 6;
    do {
      FUN_00452620(&param_1);
      iVar1 = iVar1 + -1;
    } while (iVar1 != 0);
  }
  return 1;
}


