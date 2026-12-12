// 00789d7c FUN_00789d7c [[00789d7c, 00789e20]]

bool __thiscall FUN_00789d7c(int *param_1,uint param_2)

{
  char cVar1;
  bool bVar2;
  int iVar3;
  int iVar4;
  undefined4 uStack_8;
  
  FUN_007887e5();
  iVar3 = FUN_00787dc1(param_2);
  if (iVar3 == 0) {
    bVar2 = false;
  }
  else {
    if ((param_2 & 2) != 0) {
      FUN_0078917d();
    }
    iVar3 = 0;
    uStack_8 = 0;
    do {
      bVar2 = false;
      cVar1 = FUN_0078aa85(&uStack_8);
      if (cVar1 == '\0') break;
      do {
        iVar4 = (**(code **)(*param_1 + 0x80))(uStack_8,0);
        if (iVar4 != 0) {
          (**(code **)(*param_1 + 0x94))(param_2,0xffffffff);
          bVar2 = true;
          iVar3 = iVar3 + 1;
        }
        cVar1 = FUN_0078aa85(&uStack_8);
      } while (cVar1 != '\0');
    } while (bVar2);
    bVar2 = 0 < iVar3;
  }
  return bVar2;
}


