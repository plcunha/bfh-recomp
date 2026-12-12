// 006a6f1e FUN_006a6f1e [[006a6f1e, 006a701d]]

undefined1 __thiscall FUN_006a6f1e(int *param_1,char param_2,int param_3)

{
  int iVar1;
  char cVar2;
  undefined1 uVar3;
  int *piVar4;
  int *piVar5;
  int iVar6;
  
  if (param_1[0x4c] == 0) {
    iVar6 = (int)param_2;
    if ((param_3 == -1) && (cVar2 = FUN_006a6efd(iVar6), cVar2 != '\0')) {
      param_3 = (**(code **)(param_1[-2] + 0x1bc))(*(undefined4 *)(param_1[0x35] + iVar6 * 4));
    }
    piVar5 = param_1 + param_3 + 0x2c;
    iVar1 = *piVar5;
    if (iVar6 != iVar1) {
      cVar2 = FUN_006a6efd(iVar6);
      if (cVar2 == '\0') {
        if (*piVar5 != -1) {
          (**(code **)(*param_1 + 0x54))((char)*piVar5);
        }
        *piVar5 = -1;
      }
      else if (*(int *)(param_1[0x35] + iVar6 * 4) != 0) {
        piVar4 = (int *)FUN_004753e9();
        cVar2 = (**(code **)(*piVar4 + 0x28))();
        if (cVar2 == '\0') {
          return 0;
        }
        if ((*piVar5 != -1) && (iVar6 != *piVar5)) {
          (**(code **)(*param_1 + 0x54))((char)*piVar5);
        }
        *piVar5 = iVar6;
      }
      iVar6 = *piVar5;
      if ((((iVar6 != -1) && (iVar1 != iVar6)) &&
          (piVar5 = (int *)(**(code **)(param_1[-1] + 0x14))(iVar6), piVar5 != (int *)0x0)) &&
         (piVar5[0xd] == 0)) {
        (**(code **)(*piVar5 + 0x54))(0,1);
        (**(code **)(param_1[-0x67] + 0xf0))(piVar5);
      }
    }
    uVar3 = 1;
  }
  else {
    uVar3 = 0;
  }
  return uVar3;
}


