// 0082b170 FUN_0082b170 [[0082b170, 0082b220]]

int __thiscall FUN_0082b170(int param_1,undefined4 param_2)

{
  uint uVar1;
  char cVar2;
  undefined4 uVar3;
  int iVar4;
  
  uVar3 = FUN_00826d84();
  FUN_0081408c(*(undefined4 *)(param_1 + 0xf8),0x5c1);
  FUN_0081401c(0);
  iVar4 = FUN_008483da(*(undefined4 *)(param_1 + 0x100),*(undefined1 *)(param_1 + 0xa4),param_2,
                       uVar3);
  if (iVar4 == 0) {
    iVar4 = **(int **)(param_1 + 0xd8);
    uVar3 = FUN_00848354();
    (**(code **)(iVar4 + 0x18))(uVar3);
    uVar1 = (*(undefined4 **)(param_1 + 0x100))[6];
    cVar2 = (**(code **)(**(int **)(param_1 + 0xd8) + 8))
                      (**(undefined4 **)(param_1 + 0x100),(uVar1 >> 3) + (uint)((uVar1 & 7) != 0));
    iVar4 = (-(uint)(cVar2 != '\0') & 0xfffffffa) + 6;
  }
  else {
    iVar4 = 9;
  }
  return iVar4;
}


