// 006e86bd FUN_006e86bd [[006e86bd, 006e8894]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006e86bd(int *param_1,float param_2,undefined4 param_3,undefined4 param_4)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  float10 fVar4;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if (param_2 == 0.0) {
    if (*(char *)((int)param_1 + 0x1e1) != '\0') {
      return;
    }
    FUN_006e5b94();
    return;
  }
  if ((param_2 != 3.36312e-44) && (param_2 != 4.06377e-44)) {
    if (param_2 == 4.34403e-44) {
      if (*(char *)((int)param_1 + 0x1e1) != '\0') {
        return;
      }
      (**(code **)(param_1[0x65] + 0x14))(0);
      return;
    }
    if (param_2 != 4.48416e-44) {
      return;
    }
    if ((char)param_1[0x98] != '\0') {
      return;
    }
    cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if ((cVar1 == '\0') && (iVar2 = (**(code **)(*param_1 + 0xd0))(), iVar2 != 0)) {
      FUN_006e6e12();
      return;
    }
    (**(code **)(*_DAT_0116e390 + 0xa4))(param_1);
    return;
  }
  cVar1 = (**(code **)(param_1[0x65] + 0xf8))();
  if (cVar1 == '\0') {
    if ((*(char *)((int)param_1 + 0x1e1) == '\0') &&
       (((cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar1 != '\0' ||
         (iVar2 = (**(code **)(*param_1 + 0xd0))(), iVar2 == 0)) &&
        ((int *)param_1[0x13] != (int *)0x0)))) {
      (**(code **)(*(int *)param_1[0x13] + 0x58))();
      FUN_0048f7f6();
      fVar4 = (float10)_CIsqrt();
      param_2 = (float)fVar4;
      if ((_DAT_00d259c0 < param_2) && (iVar2 = FUN_008649c7(), param_1[0x8a] + 10 < iVar2)) {
        param_1[0x89] = 0;
        iVar2 = (**(code **)(*param_1 + 0x78))();
        fStack_10 = -*(float *)(iVar2 + 0x20);
        fStack_c = -*(float *)(iVar2 + 0x24);
        fStack_8 = -*(float *)(iVar2 + 0x28);
        FUN_004128d2(&fStack_10);
        param_2 = 0.0;
        FUN_004a4436(&param_2);
        uVar3 = (**(code **)(*param_1 + 0x60))();
        FUN_004128d2(uVar3);
      }
    }
    if ((*(char *)(param_1[0x69] + 0x324) != '\0') && (*(char *)((int)param_1 + 0x1e1) == '\0')) {
      uVar3 = 0x1f;
      goto LAB_006e8875;
    }
  }
  else {
    cVar1 = (**(code **)(param_1[0x65] + 0xf8))();
    if (cVar1 == '\0') {
      return;
    }
    if (*(char *)((int)param_1 + 0x26a) == '\0') {
      return;
    }
  }
  uVar3 = 0x20;
LAB_006e8875:
  (**(code **)(*param_1 + 0x100))(uVar3,param_3,param_4);
  return;
}


