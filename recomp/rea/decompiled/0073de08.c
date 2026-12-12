// 0073de08 FUN_0073de08 [[0073de08, 0073e076]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall
FUN_0073de08(uint param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5,
            int param_6)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 *puVar6;
  undefined4 *puVar7;
  uint uStack_8;
  
  uStack_8 = param_1;
  piVar2 = (int *)FUN_00465d6f();
  iVar3 = (**(code **)(*piVar2 + 0x44))();
  if (*(int *)(iVar3 + 8) == 0) {
    iVar3 = FUN_0058ece1(0xb);
    if (iVar3 != 0) {
      cVar1 = (**(code **)(*piVar2 + 0x16c))();
      if (cVar1 == '\0') {
        FUN_00813a7e(iVar3);
      }
      else {
        piVar2 = (int *)(**(code **)(*piVar2 + 0x14))();
        piVar2 = (int *)(**(code **)(*piVar2 + 0xd0))();
        (**(code **)(*piVar2 + 0x30))(param_2,param_3,param_4,param_5,param_6);
      }
    }
  }
  else {
    uStack_8 = 0;
    FUN_0064dd45(param_4);
    if (*(int *)(param_1 + 0x38) != *(int *)(param_1 + 0x3c)) {
      puVar6 = (undefined4 *)(*(int *)(param_1 + 0x38) * 0x24 + *(int *)(param_1 + 0x58));
      puVar7 = (undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + *(int *)(param_1 + 0x58));
      for (iVar3 = 9; iVar3 != 0; iVar3 = iVar3 + -1) {
        *puVar7 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar7 = puVar7 + 1;
      }
    }
    *(undefined4 *)(*(int *)(param_1 + 0x3c) * 0x24 + *(int *)(param_1 + 0x58)) = param_3;
    if (*(int *)(param_2 + 0x38) == 1) {
      uVar4 = *(undefined4 *)(param_2 + 0x10);
    }
    else {
      uVar4 = *(undefined4 *)(param_2 + 0x14);
    }
    *(undefined4 *)(param_1 + 0x34) = uVar4;
    FUN_008139bb(&uStack_8,4);
    if (*(char *)(param_2 + 0x20) == '\0') {
      if ((uStack_8 & 1) != 0) {
        iVar3 = FUN_0058ecfc(0,8);
        *(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 8 + *(int *)(param_1 + 0x58)) = iVar3 + -1;
      }
      if ((uStack_8 & 2) != 0) {
        iVar3 = FUN_0058ecfc(0,8);
        *(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 0xc + *(int *)(param_1 + 0x58)) = iVar3 + -1;
      }
      if ((uStack_8 & 4) != 0) {
        iVar3 = FUN_0058ecfc(0,8);
        *(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x10 + *(int *)(param_1 + 0x58)) = iVar3 + -1;
      }
      if ((uStack_8 & 8) != 0) {
        iVar3 = FUN_0058ece1(1);
        *(char *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x20 + *(int *)(param_1 + 0x58)) =
             '\x01' - (iVar3 != 1);
      }
      if (*(int *)(param_2 + 0x38) == 1) {
        iVar3 = *(int *)(param_2 + 0x10);
      }
      else {
        iVar3 = *(int *)(param_2 + 0x14);
      }
      _DAT_011d3c04 = _DAT_011d3c04 + (iVar3 - *(int *)(param_1 + 0x34));
      if (*(char *)(param_2 + 0x20) == '\0') {
        if ((_DAT_00e5f3b4 != param_6) && (iVar3 = (**(code **)(*piVar2 + 0x10))(), iVar3 == 0)) {
          return;
        }
        if (((uStack_8 & 1) != 0) &&
           (iVar3 = *(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 8 + *(int *)(param_1 + 0x58)),
           iVar3 != -1)) {
          iVar5 = (**(code **)(*piVar2 + 0x74))(0);
          (**(code **)(*piVar2 + 0x80))(*(undefined4 *)(*(int *)(iVar5 + 4) + iVar3 * 4),0);
        }
        if (((uStack_8 & 2) != 0) &&
           (iVar3 = *(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 0xc + *(int *)(param_1 + 0x58)),
           iVar3 != -1)) {
          iVar5 = (**(code **)(*piVar2 + 0x74))(1);
          (**(code **)(*piVar2 + 0x80))(*(undefined4 *)(*(int *)(iVar5 + 4) + iVar3 * 4),1);
        }
        if (((uStack_8 & 4) != 0) &&
           (iVar3 = *(int *)(*(int *)(param_1 + 0x3c) * 0x24 + 0x10 + *(int *)(param_1 + 0x58)),
           iVar3 != -1)) {
          iVar5 = (**(code **)(*piVar2 + 0x74))(2);
          (**(code **)(*piVar2 + 0x80))(*(undefined4 *)(*(int *)(iVar5 + 4) + iVar3 * 4),2);
        }
        if ((uStack_8 & 8) == 0) {
          return;
        }
        (**(code **)(*piVar2 + 0x14c))
                  (*(undefined1 *)
                    (*(int *)(param_1 + 0x3c) * 0x24 + 0x20 + *(int *)(param_1 + 0x58)));
        return;
      }
    }
    *(undefined4 *)(param_2 + 0x24) = 0;
    *(undefined1 *)(param_2 + 0x20) = 0;
  }
  return;
}


