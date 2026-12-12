// 006ef2a2 FUN_006ef2a2 [[006ef2a2, 006ef342]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006ef2a2(int param_1)

{
  char cVar1;
  undefined4 uVar2;
  int iVar3;
  int *piVar4;
  int iVar5;
  int *piVar6;
  
  iVar5 = *(int *)(*(int *)(param_1 + 0x80) + 0x330);
  if (*(int *)(param_1 + 0x7c) != 0) {
    if (*(int *)(param_1 + 0x7c) == 0) {
      piVar4 = (int *)0x0;
    }
    else {
      piVar4 = *(int **)(*(int *)(param_1 + 0x7c) + 4);
    }
    cVar1 = (**(code **)(*piVar4 + 0x70))();
    if (cVar1 != '\0') {
      iVar5 = iVar5 + -1;
    }
  }
  if (0 < iVar5) {
    if (*(int *)(param_1 + 0x7c) == 0) {
      iVar3 = 0;
    }
    else {
      iVar3 = *(int *)(*(int *)(param_1 + 0x7c) + 4);
    }
    if ((iVar3 != 0) && (_DAT_0116f62c != (int *)0x0)) {
      if (*(int *)(param_1 + 0x7c) == 0) {
        piVar4 = (int *)0x0;
      }
      else {
        piVar4 = *(int **)(*(int *)(param_1 + 0x7c) + 4);
      }
      if (*(int *)(param_1 + 0x7c) == 0) {
        piVar6 = (int *)0x0;
      }
      else {
        piVar6 = *(int **)(*(int *)(param_1 + 0x7c) + 4);
      }
      iVar3 = *_DAT_0116f62c;
      uVar2 = (**(code **)(*piVar4 + 0x140))();
      uVar2 = (**(code **)(*piVar6 + 0x108))(uVar2);
      iVar3 = (**(code **)(iVar3 + 0x2c))(uVar2);
      if ((iVar3 != 0) && (*(int *)(iVar3 + 0x17c) < iVar5)) {
        return 1;
      }
    }
  }
  return 0;
}


