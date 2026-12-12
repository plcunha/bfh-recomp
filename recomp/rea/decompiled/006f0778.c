// 006f0778 FUN_006f0778 [[006f0778, 006f08fd]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

char __fastcall FUN_006f0778(int *param_1)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  float10 fVar5;
  
  if (*(char *)(param_1[0x20] + 0x32c) == '\0') {
    return '\0';
  }
  if (param_1[0x1f] != 0) {
    if (param_1[0x1f] == 0) {
      piVar4 = (int *)0x0;
    }
    else {
      piVar4 = *(int **)(param_1[0x1f] + 4);
    }
    if ((piVar4 != (int *)0x0) && (iVar2 = (**(code **)(*piVar4 + 0xc4))(), iVar2 != 0)) {
      iVar3 = (**(code **)(*(int *)(iVar2 + 0x19c) + 0x8c))();
      if (iVar3 != 0) {
        return '\0';
      }
      cVar1 = (**(code **)(*(int *)(iVar2 + 0x194) + 0x150))();
      if ((cVar1 != '\0') && (cVar1 = (**(code **)(*param_1 + 0x48))(), cVar1 != '\0')) {
        return '\0';
      }
    }
  }
  if ((param_1[5] == 0) || (cVar1 = (**(code **)(*(int *)param_1[5] + 0x1c))(), cVar1 != '\0')) {
    if (param_1[9] != 0) {
      fVar5 = (float10)(**(code **)(*(int *)param_1[9] + 0xb8))();
      if ((((float)fVar5 < 1.0) && (_DAT_00d2b098 < (float)fVar5)) &&
         (cVar1 = (**(code **)(*param_1 + 0x1a8))(), cVar1 == '\0')) {
        return '\0';
      }
      if ((param_1[9] != 0) && (cVar1 = (**(code **)(*(int *)param_1[9] + 0x1c))(), cVar1 == '\0'))
      {
        if (param_1[5] == 0) {
          return '\0';
        }
        cVar1 = (**(code **)(*(int *)param_1[5] + 0xb0))(0xffffffff);
        if (cVar1 != '\0') {
          return '\0';
        }
      }
    }
    cVar1 = (**(code **)(*param_1 + 0x20c))();
    if ((cVar1 != '\0') && (param_1[0x1f] != 0)) {
      if (param_1[0x1f] == 0) {
        piVar4 = (int *)0x0;
      }
      else {
        piVar4 = *(int **)(param_1[0x1f] + 4);
      }
      if (piVar4 != (int *)0x0) {
        iVar2 = (**(code **)(*piVar4 + 0xc4))();
        iVar3 = (**(code **)(*piVar4 + 0x54))();
        if (iVar3 == iVar2) {
          return '\0';
        }
      }
    }
    cVar1 = (**(code **)(*_DAT_0116f628 + 0x2d4))(0x10);
    if (((cVar1 == '\0') || (cVar1 = FUN_006ee973(), cVar1 == '\0')) ||
       (cVar1 = FUN_006ef209(1), cVar1 != '\0')) {
      cVar1 = (**(code **)(*param_1 + 0x1bc))();
      return '\x01' - (cVar1 != '\0');
    }
  }
  return '\0';
}


