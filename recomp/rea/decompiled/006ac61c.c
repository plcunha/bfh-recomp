// 006ac61c FUN_006ac61c [[006ac61c, 006ac738]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006ac61c(int *param_1,int param_2)

{
  int iVar1;
  char cVar2;
  int *piVar3;
  int iVar4;
  int *piVar5;
  int iVar6;
  int iStack_8;
  
  iVar1 = param_2;
  piVar3 = (int *)FUN_0050e7ad();
  if ((piVar3 != (int *)0x0) && (iVar4 = (**(code **)(*piVar3 + 0x1e4))(), -1 < iVar4)) {
    FUN_0050b473(&param_2);
    iVar4 = (**(code **)(*param_1 + 0x1bc))(iVar1);
    FUN_0050b473(&param_2);
    piVar5 = (int *)(**(code **)(*param_1 + 0x10))();
    if (((piVar5 != (int *)0x0) &&
        (((iVar4 == 0 && (param_1[0x20] == 0)) &&
         (cVar2 = (**(code **)(*piVar3 + 0x5c))(), cVar2 == '\0')))) &&
       (iVar4 = (**(code **)(**(int **)(iVar1 + 0x24) + 0x10))(), iVar4 == _DAT_00e99674)) {
      iVar1 = *(int *)(iVar1 + 0x24);
      iStack_8 = 0;
      do {
        iVar4 = (**(code **)(*piVar5 + 0x450))(iStack_8);
        piVar3 = (int *)FUN_00475a7c();
        piVar3 = (int *)(**(code **)(*piVar3 + 0x34))();
        piVar3 = (int *)(**(code **)(*piVar3 + 4))(iVar4);
        if (((piVar3 != (int *)0x0) && (iVar6 = (**(code **)(*piVar3 + 4))(), iVar6 == 4)) &&
           ((iVar6 = FUN_006a9bee(iVar4), iVar6 != 0 && (*(char *)(iVar6 + 0x381) != '\0')))) {
          if (iVar4 < 1) {
            return;
          }
          if (iVar4 != *(int *)(iVar1 + 0x398)) {
            return;
          }
          param_1[0x20] = param_2;
          return;
        }
        iStack_8 = iStack_8 + 1;
      } while (iStack_8 < 10);
    }
  }
  return;
}


