// 006ef243 FUN_006ef243 [[006ef243, 006ef2a1]]

undefined4 __fastcall FUN_006ef243(int param_1)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  
  if (*(int *)(param_1 + 0x7c) == 0) {
    piVar2 = (int *)0x0;
  }
  else {
    piVar2 = *(int **)(*(int *)(param_1 + 0x7c) + 4);
  }
  if ((((*(int *)(param_1 + 0x24) != 0) && (piVar2 != (int *)0x0)) &&
      (cVar1 = (**(code **)(*piVar2 + 0x374))(), cVar1 != '\0')) &&
     ((iVar3 = FUN_006edc7a(), iVar3 != 0 ||
      ((iVar3 = (**(code **)(**(int **)(param_1 + 0x24) + 0xf8))(), iVar3 == 0 &&
       (iVar3 = FUN_006edc94(), iVar3 < 3)))))) {
    return 1;
  }
  return 0;
}


