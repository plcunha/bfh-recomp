// 00711da5 FUN_00711da5 [[00711da5, 00711dff]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00711da5(int param_1,undefined4 param_2,byte param_3)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  
  if (((param_3 & 4) != 0) && (*(char *)(*(int *)(param_1 + 0x88) + 0x34) != '\0')) {
    piVar4 = (int *)(param_1 + 0x50);
    iVar3 = 10;
    do {
      iVar2 = FUN_008649c7();
      if ((((*piVar4 == iVar2) && (iVar2 = *(int *)(*(int *)(param_1 + -4) + 0x34), iVar2 != 0)) &&
          (piVar1 = *(int **)(iVar2 + 0x24), piVar1 != (int *)0x0)) &&
         (iVar2 = (**(code **)(*piVar1 + 0x10))(), iVar2 == _DAT_00e99668)) {
        FUN_00711b58();
      }
      piVar4 = piVar4 + 1;
      iVar3 = iVar3 + -1;
    } while (iVar3 != 0);
  }
  return;
}


