// 006e6eef FUN_006e6eef [[006e6eef, 006e7115]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006e6eef(int *param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int *piVar2;
  int iVar3;
  int iVar4;
  int *piVar5;
  int *piStack_8;
  
  if (param_1[0x31] == 0) {
    iVar3 = 0;
  }
  else {
    iVar3 = *(int *)(param_1[0x31] + 4);
  }
  piStack_8 = param_1;
  if (iVar3 != 0) {
    if (param_1[0x31] == 0) {
      iVar3 = 0;
    }
    else {
      iVar3 = *(int *)(param_1[0x31] + 4);
    }
    if (*(int **)(iVar3 + 0x44) != (int *)0x0) {
      (**(code **)(**(int **)(iVar3 + 0x44) + 0x180))(0);
    }
    if (param_1[0x31] == 0) {
      uVar1 = 0;
    }
    else {
      uVar1 = *(undefined4 *)(param_1[0x31] + 4);
    }
    (**(code **)(*_DAT_011fd0ac + 0x18))(uVar1);
  }
  if (param_1[0x32] == 0) {
    iVar3 = 0;
  }
  else {
    iVar3 = *(int *)(param_1[0x32] + 4);
  }
  if (iVar3 != 0) {
    if (param_1[0x32] == 0) {
      iVar3 = 0;
    }
    else {
      iVar3 = *(int *)(param_1[0x32] + 4);
    }
    if (*(int **)(iVar3 + 0x44) != (int *)0x0) {
      (**(code **)(**(int **)(iVar3 + 0x44) + 0x180))(0);
    }
    if (param_1[0x32] == 0) {
      uVar1 = 0;
    }
    else {
      uVar1 = *(undefined4 *)(param_1[0x32] + 4);
    }
    (**(code **)(*_DAT_011fd0ac + 0x18))(uVar1);
  }
  if ((char)param_1[0x13] != '\0') {
    *(undefined1 *)((int)param_1 + 0x4d) = 1;
    *(undefined1 *)(param_1 + 0x13) = 0;
    *(undefined1 *)(param_1 + 0x33) = 0;
    param_1[0x24] = 0;
    param_1[0x25] = -1000;
    piStack_8 = (int *)0x0;
    FUN_004a4436(&piStack_8);
    if ((int *)param_1[5] != (int *)0x0) {
      (**(code **)(*(int *)param_1[5] + 0x20))(param_2);
    }
    if ((int *)param_1[0xb] != (int *)0x0) {
      (**(code **)(*(int *)param_1[0xb] + 0x24))();
    }
    if (*(char *)(param_1[4] + 0x326) != '\0') {
      (**(code **)(*_DAT_0116f628 + 0x1f8))(param_1 + -0x65);
    }
    if (param_1[0xf] == 0) {
      iVar3 = 0;
    }
    else {
      iVar3 = *(int *)(param_1[0xf] + 4);
    }
    if (iVar3 != 0) {
      if (param_1[0xf] == 0) {
        piVar2 = (int *)0x0;
      }
      else {
        piVar2 = *(int **)(param_1[0xf] + 4);
      }
      piVar2 = (int *)(**(code **)(*piVar2 + 0xc))(_DAT_00e997f8);
      if (piVar2 != (int *)0x0) {
        (**(code **)(*piVar2 + 0x18c))(param_1 + -0x65);
      }
    }
    (**(code **)(*param_1 + 0x40))();
    piVar2 = param_1 + 0x30;
    if (*piVar2 == 0) {
      iVar3 = 0;
    }
    else {
      iVar3 = *(int *)(*piVar2 + 4);
    }
    if (iVar3 != 0) {
      if (*piVar2 == 0) {
        piVar5 = (int *)0x0;
      }
      else {
        piVar5 = *(int **)(*piVar2 + 4);
      }
      (**(code **)(*piVar5 + 0x18))(0);
      if (*piVar2 == 0) {
        iVar3 = 0;
      }
      else {
        iVar3 = *(int *)(*piVar2 + 4);
      }
      if (iVar3 == 0) {
        iVar3 = 0;
      }
      else {
        iVar3 = iVar3 + -0x194;
      }
      (**(code **)(*_DAT_0116e390 + 0xa4))(iVar3);
      param_2 = 0;
      FUN_006e9aa1(&param_2);
    }
    if (((int *)param_1[-0x41] != (int *)0x0) && (_DAT_01175788 != (int *)0x0)) {
      iVar3 = *_DAT_01175788;
      iVar4 = (**(code **)(*(int *)param_1[-0x41] + 0x38))(param_1 + -0x65);
      (**(code **)(iVar3 + 0x5c))(*(undefined4 *)(iVar4 + 0xc));
    }
    *(undefined1 *)((int)param_1 + 0xd6) = 1;
    FUN_006e5c1b();
    *(undefined1 *)(param_1 + 0x2d) = 0;
    param_1[0x39] = 0;
    (**(code **)(*param_1 + 0x2c))(0);
  }
  return;
}


