// 0079e553 FUN_0079e553 [[0079e553, 0079e675]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0079e553(int param_1,int param_2,int param_3,undefined4 param_4,ushort *param_5)

{
  char cVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  
  if (param_2 == 0) {
    if (param_3 == 0x2a) {
      cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
      if (cVar1 != '\0') {
        cVar1 = (**(code **)(*(int *)(param_1 + -8) + 0x34))();
        if (((((cVar1 != '\0') && (param_5 != (ushort *)0x0)) &&
             (piVar2 = (int *)FUN_0079e287(), piVar2 != (int *)0x0)) &&
            ((uVar6 = (**(code **)(*piVar2 + 0x60))(), *(byte *)((int)param_5 + 3) == uVar6 &&
             (piVar2 = *(int **)(param_1 + 0x18), (char)param_5[4] != '\0')))) &&
           ((piVar2 != (int *)0x0 &&
            (cVar1 = (**(code **)(*(int *)(param_1 + -8) + 0x28))(), cVar1 != '\0')))) {
          (**(code **)(*piVar2 + 0x1c))(*(undefined4 *)(param_5 + 6),(float)*param_5);
        }
      }
    }
    else if (((param_3 == 0x2b) && (cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar1 == '\0'))
            && (*(int *)param_5 == *(int *)(*(int *)(param_1 + 8) + 0x84))) {
      piVar2 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
      piVar3 = (int *)FUN_0079e287();
      if ((piVar2 != (int *)0x0) && (piVar3 != (int *)0x0)) {
        iVar4 = (**(code **)(*piVar3 + 0x60))();
        iVar5 = (**(code **)(*piVar2 + 0x60))();
        if (iVar5 == iVar4) {
          if ((char)param_5[2] == '\0') {
            (**(code **)(*(int *)(param_1 + -8) + 0x2c))();
          }
          else {
            (**(code **)(*(int *)(param_1 + -8) + 0x28))();
          }
        }
      }
    }
  }
  return;
}


