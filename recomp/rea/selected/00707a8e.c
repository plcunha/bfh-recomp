// 00707a8e FUN_00707a8e [[00707a8e, 00707ccb]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00707a8e(int param_1,undefined4 param_2,undefined4 param_3,uint param_4)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  uint uVar5;
  int iVar6;
  bool bVar7;
  float10 fVar8;
  float10 fVar9;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if (*(char *)(*(int *)(param_1 + 0x188) + 0xe0) == '\0') {
    return;
  }
  if ((param_4 & 4) != 0) {
    return;
  }
  if ((*(int **)(param_1 + -4) == (int *)0x0) ||
     (iVar2 = (**(code **)(**(int **)(param_1 + -4) + 0x50))(DAT_00d3a984,DAT_00d3a984), iVar2 == 0)
     ) {
    fVar8 = (float10)FUN_005182d1(0x21);
    fVar9 = (float10)0;
    if ((fVar9 != fVar8) && (*(char *)(param_1 + 0x184) == '\0')) {
      bVar7 = *(char *)(param_1 + 0x17c) == '\0';
      *(char *)(param_1 + 0x184) = '\x01';
      *(char *)(param_1 + 0x17c) = bVar7;
      if (bVar7) {
        fStack_10 = (float)fVar9;
        fStack_c = (float)fVar9;
        fStack_8 = (float)fVar9;
        param_4 = 0;
        cVar1 = FUN_00707641(&param_4,&fStack_10,_DAT_00e09f10);
        if (cVar1 != '\0') {
          piVar3 = (int *)(**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x84))(0);
          piVar3 = (int *)(**(code **)(*piVar3 + 0x1e8))(0);
          (**(code **)(*piVar3 + 0x10))(0);
          FUN_004a43e1();
          uVar4 = FUN_008ae610();
          *(undefined4 *)(param_1 + 0x180) = uVar4;
        }
      }
    }
    fVar9 = (float10)FUN_005182d1(0x21);
    if (fVar9 != (float10)_DAT_00d259c4) goto LAB_00707c61;
  }
  else {
    iVar2 = (**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x150))();
    if ((0 < iVar2) && (*(char *)(param_1 + 0x184) == '\0')) {
      fStack_10 = 0.0;
      *(char *)(param_1 + 0x184) = '\x01';
      uVar4 = _DAT_00e09f10;
      fStack_c = 0.0;
      fStack_8 = 0.0;
      *(undefined1 *)(param_1 + 0x17c) = 1;
      param_4 = 0;
      cVar1 = FUN_00707641(&param_4,&fStack_10,uVar4);
      if (cVar1 != '\0') {
        piVar3 = (int *)(**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x84))(0);
        piVar3 = (int *)(**(code **)(*piVar3 + 0x1e8))(0);
        (**(code **)(*piVar3 + 0x10))(0);
        FUN_004a43e1();
        uVar4 = FUN_008ae610();
        *(undefined4 *)(param_1 + 0x180) = uVar4;
      }
    }
    iVar2 = (**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x150))();
    if (iVar2 != 0) goto LAB_00707c61;
    *(undefined4 *)(param_1 + 0x180) = 0;
    *(undefined1 *)(param_1 + 0x17c) = 0;
  }
  *(undefined1 *)(param_1 + 0x184) = 0;
LAB_00707c61:
  if (*(char *)(param_1 + 0x17c) == '\0') {
    *(undefined4 *)(param_1 + 0x180) = 0;
  }
  else {
    iVar2 = *(int *)(param_1 + 0x188);
    uVar5 = FUN_00501cd9(0x33);
    *(int *)(param_1 + 0x180) = *(int *)(param_1 + 0x180) - (uVar5 & 0xff) * *(int *)(iVar2 + 0xe4);
    iVar6 = *(int *)(param_1 + 0x180);
    uVar5 = FUN_00501cd9(0x32);
    iVar6 = (uVar5 & 0xff) * *(int *)(iVar2 + 0xe4) + iVar6;
    *(int *)(param_1 + 0x180) = iVar6;
    if (iVar6 < *(int *)(iVar2 + 0xe8)) {
      iVar6 = *(int *)(iVar2 + 0xe8);
    }
    *(int *)(param_1 + 0x180) = iVar6;
  }
  return;
}


