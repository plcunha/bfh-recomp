// 006e6400 FUN_006e6400 [[006e6400, 006e6774]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006e6400(int *param_1)

{
  uint uVar1;
  char cVar2;
  int iVar3;
  int *piVar4;
  float10 fVar5;
  float fStack_1c;
  float fStack_18;
  undefined4 uStack_14;
  float fStack_10;
  uint uStack_c;
  uint uStack_8;
  
  if ((char)param_1[0x13] == '\0') {
    *(undefined1 *)(param_1 + 0x13) = 1;
    param_1[0x36] = 0;
    uStack_8 = 0;
    uStack_c = 0;
    cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if ((((cVar2 == '\0') && (iVar3 = (**(code **)(param_1[-0x65] + 0xd0))(), iVar3 != 0)) ||
        (cVar2 = (**(code **)(*param_1 + 0xf8))(), cVar2 != '\0')) &&
       ((param_1[8] != 0 || (param_1[7] != 0)))) {
      uStack_c = 0x100;
    }
    else {
      uStack_8 = 0x100;
    }
    fVar5 = (float10)(**(code **)(*_DAT_011df2c0 + 0x14))();
    param_1[0x16] = (int)(float)fVar5;
    fVar5 = (float10)FUN_00864982();
    param_1[0x17] = (int)(float)fVar5;
    *(undefined1 *)((int)param_1 + 0x4d) = 0;
    *(undefined1 *)(param_1 + 0x18) = 0;
    if ((int *)param_1[6] != (int *)0x0) {
      (**(code **)(*(int *)param_1[6] + 0x18))();
    }
    iVar3 = FUN_008649c7();
    fStack_1c = 0.0;
    param_1[0x23] = iVar3;
    fStack_18 = 0.0;
    uStack_14 = 0x3f800000;
    param_1[0x24] = 0;
    param_1[0x25] = -1000;
    FUN_004128d2(&fStack_1c);
    fStack_10 = 0.0;
    FUN_004a4436(&fStack_10);
    fStack_1c = 0.0;
    fStack_18 = 0.0;
    uStack_14 = 0;
    FUN_004128d2(&fStack_1c);
    param_1[0x34] = 0;
    *(undefined1 *)(param_1 + 0x35) = 0;
    if (*(char *)(param_1[4] + 0x325) == '\0') {
      uVar1 = uStack_8 | 0x402;
      if (param_1[-0x55] != 0) {
        uVar1 = uStack_8 | 0x1402;
      }
    }
    else {
      uStack_c = uStack_c | 0x1402;
      uVar1 = uStack_8;
    }
    uStack_8 = uVar1;
    FUN_00698d65();
    cVar2 = FUN_00698c8d();
    if (cVar2 != '\0') {
      FUN_00698dbf();
    }
    if ((int *)param_1[0xb] != (int *)0x0) {
      (**(code **)(*(int *)param_1[0xb] + 0x18))();
    }
    if ((int *)param_1[7] != (int *)0x0) {
      (**(code **)(*(int *)param_1[7] + 0x18))();
    }
    if ((int *)param_1[8] != (int *)0x0) {
      (**(code **)(*(int *)param_1[8] + 0x18))();
    }
    if (((int *)param_1[8] == (int *)0x0) ||
       (cVar2 = (**(code **)(*(int *)param_1[8] + 0x30))(), cVar2 == '\0')) {
      if (*(float *)(param_1[4] + 0x30c) <= 0.0) {
        FUN_006e5b94();
      }
      else {
        (**(code **)(*_DAT_011fd0ac + 0xd4))(param_1 + -0x65,0,*(float *)(param_1[4] + 0x30c));
      }
    }
    fVar5 = (float10)FUN_006e59c4(0x1131cb8);
    fStack_10 = (float)fVar5;
    cVar2 = (**(code **)(*param_1 + 0xf8))();
    if (cVar2 != '\0') {
      fStack_10 = 1.0;
    }
    (**(code **)(*_DAT_011fd0ac + 0xd4))(param_1 + -0x65,0x1d,fStack_10);
    if ((0.0 < *(float *)(param_1[4] + 0x2cc)) && ((int *)param_1[-0x55] != (int *)0x0)) {
      piVar4 = (int *)(**(code **)(*(int *)param_1[-0x55] + 0xc))(_DAT_00ea1ef4);
      if (piVar4 != (int *)0x0) {
        fStack_18 = *(float *)(param_1[4] + 0x2d0);
        fStack_1c = *(float *)(param_1[4] + 0x2d0);
        uStack_14 = 0x3f800000;
        fStack_10 = fStack_18;
        (**(code **)(*piVar4 + 0x10))(&fStack_1c);
      }
      uStack_8 = uStack_8 | 0x800;
    }
    if (((*(char *)(param_1[4] + 0x352) != '\0') ||
        (((int *)param_1[5] != (int *)0x0 &&
         (cVar2 = (**(code **)(*(int *)param_1[5] + 0x10))(), cVar2 != '\0')))) ||
       ((((int *)param_1[6] != (int *)0x0 &&
         (cVar2 = (**(code **)(*(int *)param_1[6] + 0x10))(), cVar2 != '\0')) ||
        ((((int *)param_1[7] != (int *)0x0 &&
          (cVar2 = (**(code **)(*(int *)param_1[7] + 0x10))(), cVar2 != '\0')) ||
         (((int *)param_1[8] != (int *)0x0 &&
          (cVar2 = (**(code **)(*(int *)param_1[8] + 0x10))(), cVar2 != '\0')))))))) {
      uStack_8 = uStack_8 | 0x800;
    }
    param_1[0x22] = param_1[0x22] + 1;
    if (*(char *)(param_1[4] + 0x326) != '\0') {
      (**(code **)(*_DAT_0116f628 + 0x1f0))(param_1 + -0x65);
    }
    if ((int *)param_1[5] != (int *)0x0) {
      (**(code **)(*(int *)param_1[5] + 0x18))();
    }
    FUN_0091cae6(uStack_c);
    if (*_DAT_0111fe38 != 0) {
      FUN_0091cae6(0);
    }
    *(undefined1 *)(param_1 + 0x38) = 0;
    param_1[0x39] = 0;
    fVar5 = (float10)FUN_00465d2c();
    param_1[0x3a] = (int)(float)fVar5;
    piVar4 = (int *)(**(code **)(*param_1 + 0x54))();
    if (((piVar4 != (int *)0x0) && (cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar2 != '\0'))
       && ((char)param_1[0x33] == '\0')) {
      (**(code **)(*piVar4 + 0x468))(0);
      (**(code **)(*piVar4 + 0x470))(0);
      if ((char)param_1[0x3b] != '\0') {
        (**(code **)(*piVar4 + 0x468))(1);
      }
    }
  }
  return;
}


