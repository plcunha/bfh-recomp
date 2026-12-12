// 005a0122 FUN_005a0122 [[005a0122, 005a0220]]

undefined4 __thiscall FUN_005a0122(int param_1,int param_2,int param_3)

{
  int iVar1;
  char cVar2;
  int iVar3;
  int unaff_retaddr;
  
  if ((*(int *)(param_1 + 0xcc) != 0) && (*(char *)(param_1 + 0xf4) == '\0')) {
    if (*(char *)(param_1 + 0xdd) == '\0') {
      while( true ) {
        cVar2 = FUN_0059f773();
        if (cVar2 == '\0') {
          *(undefined1 *)(param_1 + 0xf4) = 1;
          return 0;
        }
        if (*(int *)(param_1 + 0xe0) != -2) break;
        FUN_0059f7de(*(undefined4 *)(param_1 + 0xe4));
      }
    }
    if (*(int *)(param_1 + 0xe0) != -1) {
      if ((*(char *)(param_1 + 0xdc) == '\0') || (100 < *(int *)(param_1 + 0xe0) - param_2)) {
        FUN_008649d4();
        param_2 = FUN_008649c7();
        *(undefined1 *)(param_1 + 0xdc) = 1;
      }
      if (param_2 < *(int *)(param_1 + 0xe0)) {
        FUN_0081408c(*(undefined4 *)(param_1 + 0xec),0);
        *(undefined4 *)(param_3 + 0x10) = 0;
        *(undefined4 *)(param_3 + 0x14) = 0;
        *(undefined4 *)(param_3 + 0x38) = 1;
        return 1;
      }
    }
    iVar3 = (**(code **)(**(int **)(param_1 + 0xcc) + 0x10))
                      (*(undefined4 *)(param_1 + 0xec),*(int *)(param_1 + 0xe4));
    iVar1 = *(int *)(param_1 + 0xe4);
    if (iVar3 == iVar1) {
      FUN_0081408c(*(undefined4 *)(param_1 + 0xec),iVar1);
      *(undefined4 *)(unaff_retaddr + 0x10) = 0;
      *(undefined4 *)(unaff_retaddr + 0x14) = 0;
      *(undefined4 *)(unaff_retaddr + 0x38) = 1;
      *(undefined1 *)(param_1 + 0xdd) = 0;
      return 1;
    }
    *(undefined1 *)(param_1 + 0xf4) = 1;
  }
  return 0;
}


