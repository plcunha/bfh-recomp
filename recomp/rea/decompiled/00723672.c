// 00723672 FUN_00723672 [[00723672, 007236d9]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_00723672(int param_1,int param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  
  if ((((*(int *)(param_2 + 0x14) != 0) && (*(int *)(param_1 + 0x1a4) == 1)) &&
      (cVar1 = (**(code **)(*(int *)(param_1 + -8) + 0x120))(), cVar1 == '\0')) &&
     (*(int *)(param_1 + 0x10c) != 2)) {
    iVar2 = (**(code **)(*(int *)(param_1 + -4) + 0x14))(*(undefined4 *)(param_1 + 0xb0));
    if (((iVar2 == 0) ||
        (iVar3 = (**(code **)(**(int **)(iVar2 + 0x24) + 0x10))(), iVar3 != _DAT_00e99674)) ||
       (*(char *)(*(int *)(iVar2 + 0x24) + 0x32e) != '\0')) {
      return 1;
    }
  }
  return 0;
}


