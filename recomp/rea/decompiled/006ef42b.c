// 006ef42b FUN_006ef42b [[006ef42b, 006ef529]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006ef42b(int param_1)

{
  float fVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  int *piVar5;
  
  if (((*(char *)(param_1 + 0x68) == '\0') && (*(int **)(param_1 + 0x18) != (int *)0x0)) &&
     (cVar2 = (**(code **)(**(int **)(param_1 + 0x18) + 0x1c))(), cVar2 != '\0')) {
    cVar2 = (**(code **)(**(int **)(param_1 + 0x18) + 0x84))();
    if (cVar2 != '\0') {
      (**(code **)(*(int *)(param_1 + 4) + 0x1ec))();
      cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))();
      if (((cVar2 != '\0') && (cVar2 = FUN_006ee973(), cVar2 != '\0')) &&
         (cVar2 = (**(code **)(*_DAT_0116f628 + 0x2d4))(0x10), cVar2 != '\0')) {
        piVar5 = (int *)(**(code **)(*(int *)(param_1 + 4) + 0x84))(0);
        if (piVar5 != (int *)0x0) {
          (**(code **)(*piVar5 + 0x54c))(*(undefined4 *)(*(int *)(param_1 + 0x84) + 0x398),1);
        }
      }
      *(undefined1 *)(param_1 + 0x68) = 1;
      return 1;
    }
    iVar3 = FUN_008649c7();
    iVar3 = iVar3 - *(int *)(param_1 + 0xd0);
    fVar1 = (float)iVar3;
    if (iVar3 < 0) {
      fVar1 = fVar1 + _DAT_00d26090;
    }
    if ((*(int **)(param_1 + 0x24) != (int *)0x0) && (_DAT_00d2b0d4 < fVar1 / (float)_DAT_00d43d18))
    {
      (**(code **)(**(int **)(param_1 + 0x24) + 100))(0);
      (**(code **)(**(int **)(param_1 + 0x24) + 0x60))();
      uVar4 = FUN_008649c7();
      *(undefined4 *)(param_1 + 0xd0) = uVar4;
    }
  }
  return 0;
}


