// 0070bbab FUN_0070bbab [[0070bbab, 0070bc66]]

undefined4 __fastcall FUN_0070bbab(int param_1)

{
  char cVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  
  piVar2 = (int *)(**(code **)(*(int *)(*(int *)(param_1 + 0xc) + 0x1c4) + 0x84))(0);
  if (piVar2 == (int *)0x0) {
    iVar4 = *(int *)(*(int *)(param_1 + 0xc) + 0x240);
    if (iVar4 == 0) {
      piVar2 = (int *)0x0;
    }
    else {
      piVar2 = *(int **)(iVar4 + 4);
    }
    if (piVar2 == (int *)0x0) {
      return 0;
    }
  }
  piVar3 = (int *)FUN_0050e7ad();
  cVar1 = (**(code **)(*piVar3 + 0x208))();
  if (cVar1 == '\0') {
    piVar3 = (int *)(**(code **)(*piVar2 + 0xc4))();
  }
  else {
    piVar3 = (int *)FUN_004f83de();
  }
  iVar4 = (**(code **)(*piVar2 + 0xc4))();
  iVar5 = FUN_004f83de();
  if (iVar5 == iVar4) {
    piVar2 = (int *)FUN_0050e7ad();
    cVar1 = (**(code **)(*piVar2 + 0x20c))();
    if (cVar1 != '\0') {
      piVar3 = (int *)0x0;
    }
  }
  if ((piVar3 != (int *)0x0) &&
     (iVar4 = (**(code **)(*(int *)piVar3[9] + 0x10))(), iVar4 == DAT_00e99668)) {
    uVar6 = (**(code **)(*piVar3 + 0xc))(DAT_00e99878);
    return uVar6;
  }
  return 0;
}


