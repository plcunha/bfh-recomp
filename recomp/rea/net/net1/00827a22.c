// 00827a22 FUN_00827a22 [[00827a22, 00827ae3]]

int __thiscall FUN_00827a22(int param_1,undefined4 param_2,undefined4 param_3)

{
  uint uVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar3 = FUN_00829860(param_2);
  if (iVar3 == 0) {
    iVar3 = 9;
  }
  else {
    uVar4 = FUN_00826d44();
    FUN_0081408c(*(undefined4 *)(param_1 + 0x468),0x5c1);
    FUN_0081401c(0);
    iVar3 = FUN_008483da(*(undefined4 *)(param_1 + 0x46c),*(undefined1 *)(param_1 + 0x464),param_3,
                         uVar4);
    if (iVar3 == 0) {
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
      iVar3 = 9;
    }
  }
  return iVar3;
}


