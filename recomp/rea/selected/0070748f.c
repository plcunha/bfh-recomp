// 0070748f FUN_0070748f [[0070748f, 00707640]]

bool __fastcall FUN_0070748f(int *param_1)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  
  *(undefined1 *)((int)param_1 + 0x71) = 0;
  *(undefined1 *)((int)param_1 + 0x72) = 0;
  FUN_00494020();
  if ((char)param_1[0x1c] != '\0') {
    if (*(char *)((int)param_1 + 0x65) != '\0') {
      return false;
    }
    if ((param_1[10] == 0) && (*(float *)(param_1[0x62] + 0xc) != 0.0)) {
      *(undefined1 *)((int)param_1 + 0x65) = 1;
      iVar2 = FUN_008649c7();
      param_1[8] = iVar2;
      iVar2 = FUN_007279f0();
      param_1[0x1a] = iVar2;
      FUN_007279e3(1);
      return false;
    }
  }
  if (*(char *)((int)param_1 + 0x65) != '\0') {
    return false;
  }
  *(undefined1 *)((int)param_1 + 0x65) = 0;
  iVar2 = (**(code **)(*param_1 + 0xdc))();
  if (((iVar2 < 3) && ((char)param_1[0x59] == '\0')) && (*(int *)(param_1[0x62] + 0x24) != 0)) {
    iVar2 = FUN_008649c7();
    param_1[0x58] = iVar2;
    *(char *)(param_1 + 0x59) = '\x01';
    FUN_007279e3(3);
    if (*(int *)(param_1[0x62] + 0xa8) != 1) {
      for (piVar3 = (int *)(**(code **)(*(int *)param_1[-1] + 0xec))(); piVar3 != (int *)0x0;
          piVar3 = (int *)piVar3[0xe]) {
        iVar2 = *piVar3;
        uVar4 = (**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x84))(0,0);
        (**(code **)(iVar2 + 0x100))(0,uVar4);
      }
    }
    return true;
  }
  iVar2 = FUN_008649c7();
  param_1[8] = iVar2;
  FUN_00706d52(0);
  param_1[0x57] = *(int *)(param_1[0x62] + 0x28) + param_1[8];
  iVar2 = FUN_00729c47(param_1[8]);
  param_1[6] = iVar2;
  FUN_007279e3(4);
  cVar1 = FUN_00729cc8(0xffffffff);
  if (((cVar1 != '\0') && (*(char *)(param_1[0x62] + 0xe0) != '\0')) &&
     ((piVar3 = *(int **)param_1[0x1f], piVar3 != (int *)0x0 &&
      (iVar2 = (**(code **)(*(int *)piVar3[9] + 0x10))(), iVar2 == DAT_00e99710)))) {
    if (((char)param_1[0x5f] == '\0') || (param_1[0x60] < 1)) {
      uVar5 = 0x800;
      piVar3[0x9e] = 0;
      uVar4 = 0;
    }
    else {
      uVar5 = 0;
      piVar3[0x9e] = param_1[0x60];
      uVar4 = 0x800;
    }
    (**(code **)(*piVar3 + 0x54))(uVar4,uVar5);
  }
  return *(int *)(param_1[0x62] + 0x24) == 0;
}


