// 0072c34d FUN_0072c34d [[0072c34d, 0072c42d]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0072c34d(int *param_1,int param_2)

{
  uint uVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  int *piVar5;
  
  piVar5 = param_1 + 4;
  cVar2 = (**(code **)(*piVar5 + 0xdc))();
  if (cVar2 == '\0') {
    cVar2 = (**(code **)(*piVar5 + 0x98))();
    if (cVar2 != '\0') {
      cVar2 = (**(code **)(*param_1 + 0x40))();
      if ((cVar2 != '\0') && (*(char *)((int)param_1 + 0x59) != '\0')) {
        if (*(char *)(param_1[0x18] + 100) == '\0') {
          iVar3 = *(int *)(param_1[0x18] + 0x30);
        }
        else {
          iVar3 = 0;
        }
        param_1[10] = iVar3 + param_2;
        param_1[0x14] = 1;
        if (*(char *)((int)param_1 + 0x55) != '\0') {
          cVar2 = (**(code **)(*piVar5 + 0x98))();
          if (cVar2 != '\0') {
            cVar2 = (**(code **)(*param_1 + 0x40))();
            if (cVar2 != '\0') {
              param_1[0xf] = param_1[10];
            }
          }
        }
        uVar1 = param_1[10];
        uVar4 = FUN_008649c7();
        if (uVar4 < uVar1) {
          *(undefined1 *)((int)param_1 + 0x57) = 1;
        }
        else {
          param_1[0x14] = 2;
          FUN_0072c0f7(uVar1);
          if (*(char *)(param_1[0x18] + 0x45) != '\0') {
            iVar3 = (**(code **)(*(int *)param_1[3] + 0x50))(_DAT_00d3a964,_DAT_00d3a964);
            if (iVar3 != 0) {
              piVar5 = (int *)(**(code **)(*(int *)param_1[3] + 0x50))(_DAT_00d3a964,_DAT_00d3a964);
              (**(code **)(*piVar5 + 0x4c))();
            }
          }
        }
      }
    }
  }
  return;
}


