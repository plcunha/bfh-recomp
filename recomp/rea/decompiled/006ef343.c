// 006ef343 FUN_006ef343 [[006ef343, 006ef386]]

uint __fastcall FUN_006ef343(int param_1)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  
  uVar3 = 0;
  if (*(int *)(param_1 + 0x14) != 0) {
    cVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0xf8))();
    iVar2 = (**(code **)(**(int **)(param_1 + 0x14) + 0xa4))();
    uVar3 = (uint)(cVar1 != '\0') | iVar2 * 2;
  }
  if (*(int *)(param_1 + 0x2c) != 0) {
    iVar2 = (**(code **)(**(int **)(param_1 + 0x2c) + 0x90))();
    uVar3 = uVar3 | iVar2 * 2;
  }
  return uVar3;
}


