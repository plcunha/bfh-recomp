// 0072b21f FUN_0072b21f [[0072b21f, 0072b267]]

undefined4 __fastcall FUN_0072b21f(int param_1)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  
  piVar1 = *(int **)(param_1 + 0x18);
  iVar2 = (**(code **)(*(int *)(param_1 + 0x10) + 0xe8))();
  if ((*piVar1 == iVar2) && (*(char *)(*(int *)(param_1 + 0x60) + 0x43) == '\0')) {
LAB_0072b241:
    uVar3 = 0;
  }
  else {
    if ((uint)(*(int *)(param_1 + 0x1c) - *(int *)(param_1 + 0x18) >> 2) < 2) {
      iVar2 = (**(code **)(*(int *)(param_1 + 0x10) + 0xec))();
      if (iVar2 != -1) goto LAB_0072b241;
    }
    uVar3 = 1;
  }
  return uVar3;
}


