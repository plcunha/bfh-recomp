// 006a6609 FUN_006a6609 [[006a6609, 006a66c8]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

bool __fastcall FUN_006a6609(int param_1)

{
  int iVar1;
  int *piVar2;
  int iVar3;
  bool bVar4;
  
  if (*(char *)(param_1 + 0x2d0) != '\0') {
    return false;
  }
  if ((*(float *)(param_1 + 0x2ac) <= 0.0) && (*(float *)(param_1 + 0x2c4) <= 0.0)) {
    return true;
  }
  bVar4 = false;
  iVar1 = (**(code **)(*(int *)(param_1 + -8) + 0x7c))(0);
  if (iVar1 != 0) {
    piVar2 = (int *)(**(code **)(**(int **)(iVar1 + 0x24) + 0x58))(_DAT_00d3a92c);
    if (piVar2 == (int *)0x0) {
      iVar3 = 0;
    }
    else {
      iVar3 = (**(code **)(*piVar2 + 0x28))(_DAT_00e996a0);
    }
    bVar4 = iVar3 != 0;
    if (!bVar4) {
      if (piVar2 == (int *)0x0) {
        iVar3 = 0;
      }
      else {
        iVar3 = (**(code **)(*piVar2 + 0x28))(_DAT_00e996a4);
      }
      bVar4 = iVar3 != 0;
      if (!bVar4) {
        piVar2 = (int *)(**(code **)(**(int **)(iVar1 + 0x24) + 0x58))(_DAT_00d3a93c);
        if (piVar2 == (int *)0x0) {
          iVar1 = 0;
        }
        else {
          iVar1 = (**(code **)(*piVar2 + 0x28))(_DAT_00e996ec);
        }
        bVar4 = iVar1 != 0;
      }
    }
  }
  return bVar4;
}


