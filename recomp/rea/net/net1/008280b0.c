// 008280b0 FUN_008280b0 [[008280b0, 00828187]]

undefined4 __thiscall FUN_008280b0(int param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  int iVar4;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  int iStack_8;
  
  iStack_8 = FUN_00829860(param_2);
  if ((iStack_8 == 0) || (cVar1 = FUN_0084931f(&uStack_14,&uStack_10), cVar1 == '\0')) {
    uVar3 = 9;
  }
  else {
    iVar2 = FUN_0058ece1(1);
    uVar3 = FUN_0058ece1(0x20);
    iVar4 = *(int *)(param_1 + 0x470);
    if (*(char *)(iVar4 + 0x20) == '\0') {
      if (iVar2 == 1) {
        FUN_00827270(iStack_8,uStack_c);
      }
      cVar1 = FUN_00848c05(uStack_14,uStack_10);
      iVar4 = FUN_00827a22(param_2,uVar3);
      if (iVar4 == 0) {
        if (cVar1 == '\0') {
          FUN_00827daf(param_2,0xd);
        }
        *(undefined4 *)(param_1 + 0x440) = 0;
      }
      else {
        FUN_00827daf(param_2,6);
      }
      uVar3 = 0;
    }
    else {
      *(undefined4 *)(iVar4 + 0x24) = 0;
      *(undefined1 *)(iVar4 + 0x20) = 0;
      uVar3 = 9;
    }
  }
  return uVar3;
}


