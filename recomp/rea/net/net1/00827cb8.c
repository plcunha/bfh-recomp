// 00827cb8 FUN_00827cb8 [[00827cb8, 00827d65]]

undefined4 __thiscall FUN_00827cb8(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  uint uVar5;
  
  iVar2 = FUN_00829860(param_2);
  if (iVar2 == 0) {
LAB_00827cd0:
    uVar4 = 9;
  }
  else {
    if ((*(int *)(param_1 + 0x438) != 0) && (uVar5 = 0, *(int *)(param_1 + 0x438) != 0)) {
      piVar3 = (int *)(param_1 + 0x38);
      do {
        if (*piVar3 == param_2) goto LAB_00827cd0;
        uVar5 = uVar5 + 1;
        piVar3 = piVar3 + 1;
      } while (uVar5 < *(uint *)(param_1 + 0x438));
    }
    iVar1 = **(int **)(param_1 + 0x45c);
    uVar4 = FUN_00848354();
    (**(code **)(iVar1 + 0x18))(uVar4);
    if (*(char *)(iVar2 + 0x38) != '\0') {
      *(int *)(param_1 + 0x518) = *(int *)(param_1 + 0x518) + 1;
    }
    if (*(int *)(param_1 + 0x514) < *(int *)(param_1 + 0x518)) {
      *(int *)(param_1 + 0x518) = *(int *)(param_1 + 0x514);
    }
    iVar2 = 3;
    do {
      FUN_008270b5(param_3,param_4);
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
    *(int *)(param_1 + 0x38 + *(int *)(param_1 + 0x438) * 4) = param_2;
    *(int *)(param_1 + 0x438) = *(int *)(param_1 + 0x438) + 1;
    uVar4 = 0;
  }
  return uVar4;
}


