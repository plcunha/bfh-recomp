// 006a6bba FUN_006a6bba [[006a6bba, 006a6e7f]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 __thiscall
FUN_006a6bba(int *param_1,int *param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5,
            undefined4 param_6,int param_7,undefined4 param_8,undefined4 param_9)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  int *piVar4;
  int *piVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  undefined4 uVar9;
  undefined4 uStack_14;
  int *piStack_10;
  undefined1 uStack_5;
  
  if (param_1[0xb3] != 0) {
    return 0;
  }
  uStack_5 = 1;
  if ((param_2 == (int *)0x0) ||
     (piVar2 = (int *)(**(code **)(*_DAT_01199520 + 0x30))(param_7), piVar2 == (int *)0x0))
  goto LAB_006a6e50;
  iVar3 = (**(code **)(*_DAT_0116e390 + 0xc))(_DAT_00d3a704);
  cVar1 = (**(code **)(*piVar2 + 0x74))();
  if ((cVar1 != '\0') &&
     ((iVar3 != 0 && (piVar4 = (int *)(**(code **)(param_1[0x65] + 0x10))(), piVar4 != (int *)0x0)))
     ) {
    piStack_10 = (int *)0x1;
    uStack_14 = 2;
    piVar5 = (int *)FUN_0091cb47();
    piVar5 = (int *)(**(code **)(*piVar5 + 0xc))(_DAT_00e9982c);
    if (piVar5 != (int *)0x0) {
      iVar3 = (**(code **)(*piVar4 + 0x108))();
      iVar6 = (**(code **)(*piVar5 + 0xa4))();
      if (iVar6 == iVar3) {
        piStack_10 = (int *)0x0;
        uStack_14 = 0;
      }
    }
    iVar3 = (**(code **)(*_DAT_01199520 + 0x78))(param_7,param_6,piStack_10,0);
    iVar6 = (**(code **)(*_DAT_01199520 + 0x78))(param_7,param_6,uStack_14,0);
    piStack_10 = (int *)0x0;
    cVar1 = FUN_0046659c();
    if (cVar1 == '\0') {
      piStack_10 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
    }
    if ((iVar3 != 0) && (*(int *)(iVar3 + 0x14) != 0)) {
      cVar1 = FUN_0046659c();
      if ((cVar1 == '\0') && (piStack_10 != (int *)0x0)) {
        iVar7 = (**(code **)(*piVar4 + 0x108))();
        iVar8 = (**(code **)(*piStack_10 + 0x108))();
        if (iVar8 != iVar7) goto LAB_006a6d15;
        uVar9 = 1;
      }
      else {
LAB_006a6d15:
        uVar9 = 0;
      }
      iVar7 = *_DAT_0116e390;
      uVar9 = (**(code **)(*piVar4 + 0x108))(uVar9);
      uVar9 = (**(code **)(*piVar4 + 0x108))(uVar9);
      (**(code **)(iVar7 + 0x5c))(0xd,iVar3,uVar9);
    }
    if ((iVar6 != 0) && (*(int *)(iVar6 + 0x14) != 0)) {
      cVar1 = FUN_0046659c();
      if ((cVar1 == '\0') && (piStack_10 != (int *)0x0)) {
        iVar3 = (**(code **)(*piVar4 + 0x108))();
        iVar7 = (**(code **)(*piStack_10 + 0x108))();
        if (iVar7 == iVar3) goto LAB_006a6d85;
        uVar9 = 1;
      }
      else {
LAB_006a6d85:
        uVar9 = 0;
      }
      iVar3 = *_DAT_0116e390;
      iVar7 = (**(code **)(*piVar4 + 0x108))(uVar9);
      iVar7 = (**(code **)(*piVar4 + 0x108))(2 - (uint)(iVar7 != 1));
      (**(code **)(iVar3 + 0x5c))(0xd,iVar6,2 - (uint)(iVar7 != 1));
    }
  }
  cVar1 = (**(code **)(*piVar2 + 0x70))();
  if (cVar1 != '\0') {
    *(undefined1 *)(param_1 + 0xf4) = 1;
    (**(code **)(*param_2 + 0x100))(0,0,0);
    iVar3 = (**(code **)(*_DAT_0116e390 + 0xc))(_DAT_00d3a704);
    if (iVar3 != 0) {
      iVar3 = *_DAT_0116f628;
      uVar9 = (**(code **)(*param_1 + 0x60))(0,0x3f800000,0,0xffffffff,0,1,0,0,1);
      FUN_0044e15a(uVar9);
      (**(code **)(iVar3 + 0xec))(param_1,_DAT_00d2b088,0,0,0,0xffffffff,0,0,0);
    }
    uStack_5 = 0;
  }
LAB_006a6e50:
  param_1[0xdf] = param_7;
  FUN_00780482(param_2,param_3,param_4,param_5,param_6,param_7,param_8,param_9);
  return uStack_5;
}


