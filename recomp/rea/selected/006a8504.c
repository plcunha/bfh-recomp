// 006a8504 FUN_006a8504 [[006a8504, 006a8660]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006a8504(int *param_1)

{
  bool bVar1;
  bool bVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int *piVar7;
  
  uVar4 = FUN_008649c7();
  if (uVar4 <= (uint)param_1[0x8d]) {
    return;
  }
  if (param_1[0x8c] == 0) {
    iVar5 = 0;
  }
  else {
    iVar5 = *(int *)(param_1[0x8c] + 4);
  }
  if (iVar5 != 0) {
    iVar5 = (**(code **)(param_1[0x65] + 0x10))();
    iVar6 = (**(code **)(*DAT_011fd0b4 + 0x30))();
    if ((iVar6 != iVar5) || (bVar2 = true, param_1[0xd0] != 0)) {
      bVar2 = false;
    }
    bVar1 = false;
    if (((int *)param_1[0x11] == (int *)0x0) ||
       (iVar5 = (**(code **)(*(int *)param_1[0x11] + 0x7c))(), iVar5 != 0)) {
      bVar1 = true;
    }
    if (param_1[0x99] == 0) {
      iVar5 = 0;
    }
    else {
      iVar5 = *(int *)(param_1[0x99] + 0x24);
    }
    cVar3 = (**(code **)(*DAT_0116f628 + 0xe4))();
    if ((((cVar3 != '\0') && (iVar5 != 0)) && (!bVar1)) &&
       ((!bVar2 && ((float)param_1[0xa9] <= *_DAT_0111e3b0)))) {
      (**(code **)(*param_1 + 0x60))();
      iVar5 = FUN_0091d886();
      if (((iVar5 == 0) &&
          ((param_1[0xb3] == 0 && (cVar3 = (**(code **)(param_1[0x65] + 0x120))(), cVar3 == '\0'))))
         && (cVar3 = FUN_006a7117(), cVar3 == '\0')) {
        if (param_1[0x8c] == 0) {
          piVar7 = (int *)0x0;
        }
        else {
          piVar7 = *(int **)(param_1[0x8c] + 4);
        }
        (**(code **)(*piVar7 + 0x100))(0,0,0);
        goto LAB_006a863f;
      }
    }
    if (param_1[0x8c] == 0) {
      piVar7 = (int *)0x0;
    }
    else {
      piVar7 = *(int **)(param_1[0x8c] + 4);
    }
    (**(code **)(*piVar7 + 0x100))(1,0,0);
  }
LAB_006a863f:
  iVar5 = FUN_008649c7();
  iVar6 = FUN_008ae646();
  param_1[0x8d] = iVar5 + iVar6 * 0x1e;
  return;
}


