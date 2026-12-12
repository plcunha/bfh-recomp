// 0082b363 FUN_0082b363 [[0082b363, 0082b3da]]

int __fastcall FUN_0082b363(int param_1)

{
  uint uVar1;
  char cVar2;
  
  FUN_0081408c(*(undefined4 *)(param_1 + 0xf8),0x5c1);
  FUN_0081401c(0);
  cVar2 = FUN_0084924a(4);
  if (cVar2 == '\0') {
    return 9;
  }
  uVar1 = (*(undefined4 **)(param_1 + 0x100))[6];
  cVar2 = (**(code **)(**(int **)(param_1 + 0xd8) + 8))
                    (**(undefined4 **)(param_1 + 0x100),(uVar1 >> 3) + (uint)((uVar1 & 7) != 0));
  return (-(uint)(cVar2 != '\0') & 0xfffffffa) + 6;
}


