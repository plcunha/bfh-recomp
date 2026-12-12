// 007a7f28 FUN_007a7f28 [[007a7f28, 007a813f]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007a7f28(int *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  uint uVar5;
  undefined4 uStack_1c;
  undefined4 uStack_14;
  
  FUN_0065a6b9(param_2,param_3,param_4);
  if (param_2 == 0) {
    uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
    if ((uVar5 & 0x10) != 0) {
LAB_007a809b:
      if (*(char *)((int)param_1 + 0x25d) == '\0') {
        param_1[0xa7] = _DAT_00d2b170;
        *(undefined1 *)(param_1 + 0x97) = 1;
        (**(code **)(*param_1 + 0x54))(0x800,0);
        if ((int *)param_1[0x22] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x22] + 0x40))(1);
        }
      }
LAB_007a80d4:
      if ((((param_2 != 0) && (param_2 != 4)) && (param_2 != 1)) &&
         ((param_2 != 5 && (param_2 != 0x18)))) {
        return;
      }
    }
  }
  else if (param_2 == 1) {
    uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
    iVar1 = _DAT_00d2b088;
    if ((uVar5 & 0x10) != 0) {
      *(undefined1 *)(param_1 + 0x97) = 0;
      param_1[0xa7] = iVar1;
      goto LAB_007a7fa6;
    }
  }
  else {
    if (param_2 == 4) goto LAB_007a809b;
    if (param_2 == 5) {
      uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))();
      if (((uVar5 & 1) != 0) ||
         (uVar5 = (**(code **)(*(int *)(param_1[0x96] + 0x370) + 0x14))(), (uVar5 & 0x21) != 0)) {
        uVar4 = (**(code **)(*param_1 + 0x60))();
        FUN_0044e15a(uVar4);
        (**(code **)(*_DAT_011d8368 + 0x6c))(uStack_1c,uStack_14);
        uVar4 = 0;
        FUN_0091cb47(0);
        cVar2 = FUN_0091d408(uVar4);
        if (cVar2 == '\0') {
          *(undefined1 *)(param_1 + 0x97) = 1;
          goto LAB_007a7fa6;
        }
      }
      iVar1 = _DAT_00d2b088;
      *(undefined1 *)(param_1 + 0x97) = 0;
      param_1[0xa7] = iVar1;
    }
    else {
      if (param_2 != 0x18) goto LAB_007a80d4;
      param_1[0xa7] = _DAT_00d2b170;
      *(undefined1 *)(param_1 + 0x97) = 0;
      (**(code **)(*param_1 + 0x54))(0,0x800);
      piVar3 = (int *)thunk_FUN_004f8524();
      if ((piVar3 != (int *)0x0) && (cVar2 = (**(code **)(*piVar3 + 0x70))(), cVar2 != '\0')) {
        *(undefined1 *)((int)param_1 + 0x25d) = 1;
      }
    }
LAB_007a7fa6:
    if ((int *)param_1[0x22] != (int *)0x0) {
      (**(code **)(*(int *)param_1[0x22] + 0x40))(0);
    }
  }
  piVar3 = (int *)FUN_00411409();
  if (piVar3 != (int *)0x0) {
    cVar2 = (**(code **)(*piVar3 + 0x78))();
    param_4 = 0;
    if (cVar2 == '\0') goto LAB_007a8107;
  }
  param_4 = 1;
LAB_007a8107:
  if ((*(char *)(param_1[0x96] + 0x724) == '\0') && (param_2 != 0x18)) {
    uVar5 = param_1[0x96] & 0xffffff00;
  }
  else {
    uVar5 = 1;
  }
  FUN_008793de((char)param_1[0x97],uVar5,param_4);
  return;
}


