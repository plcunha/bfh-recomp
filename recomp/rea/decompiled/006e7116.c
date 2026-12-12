// 006e7116 FUN_006e7116 [[006e7116, 006e724d] [006e724f, 006e7267] [006e7269, 006e746d]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 __thiscall
FUN_006e7116(int *param_1,int *param_2,undefined4 param_3,undefined4 param_4,float *param_5,
            undefined4 param_6,int param_7)

{
  float fVar1;
  float fVar2;
  char cVar3;
  undefined1 uVar4;
  int *piVar5;
  int iVar6;
  float *pfVar7;
  int iVar8;
  bool bVar9;
  float10 fVar10;
  int *piStack_10;
  
  if (*(char *)((int)param_1 + 0x1e1) == '\x01') {
    return 1;
  }
  if ((char)param_1[0x98] != '\0') {
    (**(code **)(*_DAT_011fd0ac + 0xd4))();
    return 0;
  }
  *(undefined1 *)(param_1 + 0x92) = 1;
  piVar5 = (int *)(**(code **)(*_DAT_01199520 + 0x30))();
  fVar10 = (float10)(**(code **)(param_1[0x65] + 0xe0))();
  if ((fVar10 == (float10)_DAT_00d259c4) || (cVar3 = (**(code **)(*piVar5 + 0x68))(), cVar3 != '\0')
     ) {
    param_1[0x89] = param_7;
  }
  FUN_004128d2();
  iVar6 = FUN_008649c7();
  param_1[0x8a] = iVar6;
  pfVar7 = (float *)(**(code **)(*param_1 + 0x60))();
  piStack_10 = (int *)(*param_5 + *pfVar7);
  piVar5 = (int *)(pfVar7[2] + param_5[2]);
  FUN_004128d2();
  bVar9 = param_2 == (int *)0x0;
  if (bVar9) {
    piStack_10 = (int *)0x0;
  }
  else {
    (**(code **)(*param_2 + 0x18))();
  }
  FUN_004a4436();
  if (((bVar9) && (piStack_10 != (int *)0x0)) && (*piStack_10 = *piStack_10 + -1, *piStack_10 == 0))
  {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z();
  }
  if (((!bVar9) && (piVar5 != (int *)0x0)) && (*piVar5 = *piVar5 + -1, *piVar5 == 0)) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z();
  }
  if (_DAT_011790d4 != 0) {
    piVar5 = (int *)param_1[0x6c];
    if ((piVar5 != (int *)0x0) && (iVar6 = (**(code **)(*piVar5 + 0x24))(), iVar6 != 0)) {
      piVar5 = (int *)(**(code **)(*(int *)param_1[0x6c] + 0x24))();
      (**(code **)(*piVar5 + 0x60))();
    }
  }
  if (param_1[0x6a] == 0) {
    return 0;
  }
  cVar3 = (**(code **)(param_1[0x65] + 0xf8))();
  if ((cVar3 != '\0') && ((param_1[0x6d] != 0 || (param_1[0x6c] != 0)))) {
    return 0;
  }
  iVar6 = -1;
  if (*(float *)(param_1[0x69] + 0x348) != 0.0) {
    fVar1 = *(float *)(param_1[0x69] + 0x348);
    iVar8 = FUN_008649c7();
    fVar2 = (float)(iVar8 - param_1[0x88]);
    if (iVar8 - param_1[0x88] < 0) {
      fVar2 = fVar2 + _DAT_00d26090;
    }
    if (fVar1 <= fVar2 / (float)_DAT_00d43d18) goto LAB_006e732d;
  }
  iVar6 = *(int *)(param_1[0x69] + 0x344);
LAB_006e732d:
  if (param_2 == (int *)0x0) {
    piStack_10 = (int *)0x0;
  }
  else {
    piStack_10 = (int *)thunk_FUN_004f8524();
  }
  iVar8 = FUN_00658aed();
  if ((((iVar6 != -1) && (piStack_10 != (int *)0x0)) && (iVar6 != param_7)) && (iVar8 != 0)) {
    FUN_0091cb47();
    cVar3 = FUN_00658005();
    if (cVar3 == '\0') {
      cVar3 = (**(code **)(*_DAT_0116f628 + 0x158))();
      if (cVar3 == '\0') {
        return 0;
      }
      (**(code **)(*_DAT_0116f628 + 0xec))(param_2,_DAT_00d72170,0,0,0,0xffffffff,0,0,0);
      return 0;
    }
  }
  if (*(float *)(param_1[0x69] + 0x338) != 0.0) {
    FUN_008649c7();
  }
  uVar4 = (**(code **)(*(int *)param_1[0x6a] + 0x28))();
  return uVar4;
}


