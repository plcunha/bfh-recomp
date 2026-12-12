// 0074ce4b FUN_0074ce4b [[0074ce4b, 0074cf59]]

int __thiscall FUN_0074ce4b(int param_1,undefined4 param_2)

{
  int iVar1;
  char cVar2;
  undefined4 uVar3;
  int *piVar4;
  
  iVar1 = *(int *)(param_1 + 8);
  if (iVar1 == 1) {
    uVar3 = FUN_00747ffc(param_2);
  }
  else if (iVar1 == 2) {
    uVar3 = FUN_0074816d(param_2);
  }
  else {
    if (iVar1 == 3) {
      piVar4 = (int *)FUN_00465d6f();
      if (piVar4 != (int *)0x0) {
        piVar4 = (int *)(**(code **)(*piVar4 + 0x10))();
        if (piVar4 != (int *)0x0) {
          cVar2 = (**(code **)(*piVar4 + 0x47c))();
          if (cVar2 != '\0') {
            uVar3 = FUN_00749026(param_2);
            goto LAB_0074cf49;
          }
        }
      }
      uVar3 = 0;
    }
    else {
      if (iVar1 != 4) {
        if (iVar1 == 5) {
          uVar3 = FUN_0074cc86(param_2);
        }
        else if (iVar1 == 6) {
          uVar3 = FUN_00748514(param_2);
        }
        else {
          uVar3 = (**(code **)(*(int *)(param_1 + -600) + 0x78))();
        }
        goto LAB_0074cf49;
      }
      uVar3 = 1;
    }
    uVar3 = FUN_007499c5(param_2,uVar3);
  }
LAB_0074cf49:
  FUN_00478dfc(uVar3);
  return param_1 + 0x100;
}


