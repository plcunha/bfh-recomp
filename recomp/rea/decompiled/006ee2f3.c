// 006ee2f3 FUN_006ee2f3 [[006ee2f3, 006ee325]]

uint __fastcall FUN_006ee2f3(int param_1)

{
  char cVar1;
  uint in_EAX;
  int iVar2;
  
  if (*(int *)(param_1 + 0x14) == 0) {
    return in_EAX & 0xffffff00;
  }
  iVar2 = (**(code **)(**(int **)(param_1 + 0x14) + 0xdc))();
  if (iVar2 < 1) {
    cVar1 = (**(code **)(**(int **)(param_1 + 0x14) + 0x6c))(1);
    if (cVar1 == '\0') {
      return 0;
    }
  }
  return 1;
}


