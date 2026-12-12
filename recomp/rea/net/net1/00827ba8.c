// 00827ba8 FUN_00827ba8 [[00827ba8, 00827cb7]]

int __thiscall FUN_00827ba8(int param_1,undefined4 param_2)

{
  uint uVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  
  uVar4 = param_2;
  iVar3 = FUN_00829860(param_2);
  if (iVar3 == 0) {
    iVar3 = 5;
  }
  else {
    FUN_0081408c(*(undefined4 *)(param_1 + 0x468),0x5c1);
    FUN_0081401c(0);
    FUN_0084924a(2);
    param_2 = uVar4;
    FUN_00813f05(&param_2,8);
    param_2 = FUN_00826d44();
    FUN_00813f05(&param_2,0x20);
    iVar3 = FUN_008a7be2();
    FUN_0058ed1d(iVar3 != 0);
    iVar3 = *(int *)(param_1 + 0x46c);
    if (*(char *)(iVar3 + 0x20) == '\0') {
      iVar3 = **(int **)(param_1 + 0x45c);
      uVar4 = FUN_00848354();
      (**(code **)(iVar3 + 0x18))(uVar4);
      uVar1 = (*(undefined4 **)(param_1 + 0x46c))[6];
      cVar2 = (**(code **)(**(int **)(param_1 + 0x45c) + 8))
                        (**(undefined4 **)(param_1 + 0x46c),(uVar1 >> 3) + (uint)((uVar1 & 7) != 0))
      ;
      iVar3 = (-(uint)(cVar2 != '\0') & 0xfffffffa) + 6;
    }
    else {
      *(undefined4 *)(iVar3 + 0x24) = 0;
      *(undefined1 *)(iVar3 + 0x20) = 0;
      iVar3 = 9;
    }
  }
  return iVar3;
}


