// 00827fcb FUN_00827fcb [[00827fcb, 008280af]]

undefined4 __thiscall FUN_00827fcb(int param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  int iStack_8;
  
  iStack_8 = FUN_00829860(param_2);
  if (iStack_8 == 0) {
    *(undefined4 *)(param_1 + 0x440) = 0;
  }
  else {
    cVar1 = FUN_0084931f(&uStack_14,&uStack_10);
    if (cVar1 != '\0') {
      iVar2 = FUN_0058ece1(1);
      iVar3 = FUN_0058ece1(0x20);
      FUN_0058ece1(0x20);
      iVar4 = *(int *)(param_1 + 0x470);
      if (*(char *)(iVar4 + 0x20) != '\0') {
        *(undefined4 *)(iVar4 + 0x24) = 0;
        *(undefined1 *)(iVar4 + 0x20) = 0;
        return 9;
      }
      if (iVar2 == 1) {
        FUN_00827270(iStack_8,uStack_c);
      }
      cVar1 = FUN_00848c05(uStack_14,uStack_10);
      iVar4 = FUN_00826d84();
      FUN_00826e42(iVar4 - iVar3);
      if (cVar1 == '\0') {
        FUN_00827daf(param_2,0xd);
      }
      *(undefined4 *)(param_1 + 0x440) = 0;
      return 0;
    }
  }
  return 9;
}


