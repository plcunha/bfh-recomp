// 0082b221 FUN_0082b221 [[0082b221, 0082b2d7]]

int __fastcall FUN_0082b221(int param_1)

{
  uint uVar1;
  char cVar2;
  undefined4 uVar3;
  int iVar4;
  
  uVar3 = FUN_00826d84();
  *(undefined4 *)(*(int *)(param_1 + 0xbc) + 0x84) = uVar3;
  FUN_0081408c(*(undefined4 *)(param_1 + 0xf8),0x5c1);
  FUN_0081401c(0);
  iVar4 = FUN_00848368(*(undefined4 *)(param_1 + 0x100),*(undefined1 *)(param_1 + 0xa4),uVar3);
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


