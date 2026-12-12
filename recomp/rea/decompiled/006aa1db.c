// 006aa1db FUN_006aa1db [[006aa1db, 006aa2b4]]

int __thiscall FUN_006aa1db(int *param_1,int param_2)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int *piVar6;
  int iStack_8;
  
  if (((param_2 != 0) && (*(int **)(param_2 + 0x70) != (int *)0x0)) &&
     (iVar3 = (**(code **)(**(int **)(param_2 + 0x70) + 0x40))(), *(char *)(iVar3 + 0x13) != '\0'))
  {
    iVar3 = (**(code **)(**(int **)(param_2 + 0x70) + 0x40))();
    iVar4 = (**(code **)(*param_1 + 0x7c))(0);
    if (iVar4 != 0) {
      for (iVar5 = *(int *)(iVar3 + 0x18); iVar5 != *(int *)(iVar3 + 0x1c); iVar5 = iVar5 + 0x1c) {
        if (*(int **)(iVar4 + 0x24) != (int *)0x0) {
          (**(code **)(**(int **)(iVar4 + 0x24) + 0x28))();
          cVar2 = FUN_008594a2();
          if (cVar2 != '\0') {
            return iVar4;
          }
        }
      }
    }
    iStack_8 = 0;
    param_1 = param_1 + 0x10;
    do {
      for (iVar4 = *(int *)(iVar3 + 0x18); iVar4 != *(int *)(iVar3 + 0x1c); iVar4 = iVar4 + 0x1c) {
        for (piVar6 = (int *)param_1[-1]; piVar6 != (int *)*param_1; piVar6 = piVar6 + 1) {
          if ((*piVar6 != 0) && (piVar1 = *(int **)(*piVar6 + 0x24), piVar1 != (int *)0x0)) {
            (**(code **)(*piVar1 + 0x28))();
            cVar2 = FUN_008594a2();
            if (cVar2 != '\0') {
              return *piVar6;
            }
          }
        }
      }
      iStack_8 = iStack_8 + 1;
      param_1 = param_1 + 4;
    } while (iStack_8 < 3);
  }
  return 0;
}


