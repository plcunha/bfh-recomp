// 007236da FUN_007236da [[007236da, 0072377e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007236da(int param_1,int param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  undefined4 unaff_ESI;
  
  if ((*(int *)(param_2 + 0x14) != 0) && (*(int *)(param_1 + 0x1a4) == 1)) {
    cVar1 = (**(code **)(*(int *)(param_1 + -8) + 0x120))();
    if (((cVar1 == '\0') && (*(int *)(param_1 + 0x10c) != 2)) &&
       (((iVar2 = (**(code **)(*(int *)(param_1 + -4) + 0x14))(*(undefined4 *)(param_1 + 0xb0)),
         iVar2 == 0 ||
         (iVar3 = (**(code **)(**(int **)(iVar2 + 0x24) + 0x10))(), iVar3 != _DAT_00e99674)) ||
        (*(char *)(*(int *)(iVar2 + 0x24) + 0x32e) != '\0')))) {
      iVar2 = (**(code **)(*(int *)(param_1 + -8) + 0x7c))(0);
      if (iVar2 != 0) {
        FUN_006ee717();
      }
      if (*(int *)(param_1 + 0x2dc) == 0) {
        (**(code **)(**(int **)(param_1 + 0x168 + *(int *)(param_1 + 0x1a4) * 8) + 0x1c))
                  (unaff_ESI,0);
      }
    }
  }
  return;
}


