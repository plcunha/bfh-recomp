// 006e932a FUN_006e932a [[006e932a, 006e9527]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006e932a(int *param_1,char param_2)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 uVar6;
  undefined4 uStack_c;
  
  if (((param_2 == '\0') &&
      (iVar3 = (**(code **)(*(int *)param_1[4] + 0x88))(), *(int *)(iVar3 + 0x14) != 0)) &&
     (cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar2 == '\0')) {
    return;
  }
  uVar4 = _DAT_00d2b088;
  if ((char)param_1[0x33] != '\0') goto LAB_006e9519;
  piVar1 = param_1 + -0x65;
  uVar4 = (**(code **)(*piVar1 + 0x60))();
  cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))();
  if ((cVar2 == '\0') && (iVar3 = (**(code **)(*piVar1 + 0xd0))(), iVar3 != 0)) {
LAB_006e93e0:
    if (*(char *)((int)param_1 + 0xe1) == '\0') {
      iVar5 = (**(code **)(*piVar1 + 0x78))(0,0,0,0);
      iVar3 = *_DAT_0116f628;
      uVar6 = (**(code **)(*param_1 + 0xd0))(0,uVar4,param_1 + 0x26,iVar5 + 0x20,piVar1,0,0,0);
      uVar6 = (**(code **)(*piVar1 + 200))(param_1[0x24],uVar6);
      (**(code **)(iVar3 + 0x128))(uVar6);
    }
  }
  else {
    iVar3 = param_1[0x25];
    iVar5 = FUN_008649c7();
    if (iVar3 < iVar5 + -1) goto LAB_006e93e0;
    if (iVar3 != -1000) {
      (**(code **)(*piVar1 + 100))(param_1 + 0x29);
    }
  }
  if (param_1[6] != 0) {
    if (param_1[0x2c] == 0) {
      uStack_c = 0;
    }
    else {
      uStack_c = *(undefined4 *)(param_1[0x2c] + 4);
    }
    iVar3 = *(int *)param_1[6];
    FUN_0044e15a(param_1 + 0x26);
    FUN_0044e15a(uVar4);
    (**(code **)(iVar3 + 0x20))(uStack_c,param_1[0x24]);
  }
  FUN_006e6e12();
  if ((param_2 != '\0') && (iVar3 = (**(code **)(*param_1 + 0x100))(), iVar3 != 0)) {
    iVar3 = (**(code **)(*param_1 + 0x100))();
    iVar3 = (**(code **)(**(int **)(iVar3 + 0x24) + 0x10))();
    if (iVar3 == _DAT_00e99710) {
      (**(code **)(*param_1 + 0x100))();
      FUN_006e6e12();
    }
  }
  iVar3 = (**(code **)(*piVar1 + 0xd0))();
  if ((iVar3 == 0) ||
     (cVar2 = (**(code **)(*_DAT_0116f628 + 0x158))(), uVar4 = _DAT_00d2b088, cVar2 == '\0')) {
    uVar4 = 0;
  }
LAB_006e9519:
  (**(code **)(*_DAT_011fd0ac + 0xd4))(param_1 + -0x65,0x20,uVar4);
  return;
}


