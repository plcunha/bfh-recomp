// 006a6721 FUN_006a6721 [[006a6721, 006a680e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006a6721(int *param_1,int *param_2,undefined4 param_3)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  int *piVar4;
  
  if (param_2 != (int *)0x0) {
    piVar2 = (int *)(**(code **)(*param_2 + 0x318))(&param_2,param_3);
    piVar2 = (int *)*piVar2;
    if (param_2 != (int *)0x0) {
      (**(code **)(*param_2 + 8))();
    }
    if ((((piVar2 != (int *)0x0) || (piVar2 = (int *)param_1[0x3a], piVar2 != (int *)0x0)) ||
        ((iVar3 = (**(code **)(*param_1 + 0x5c))(), iVar3 != 0 &&
         (piVar2 = *(int **)(iVar3 + 0x1b0), piVar2 != (int *)0x0)))) &&
       (FUN_006a5b5d(0x3f800000), (int *)param_1[-0x57] != piVar2)) {
      iVar3 = (**(code **)(*piVar2 + 0xa4))();
      if (iVar3 != 0) {
        piVar4 = (int *)(**(code **)(*piVar2 + 0xa4))();
        (**(code **)(*piVar4 + 0x4c))(_DAT_00ea1ee4,0);
        (**(code **)(*piVar2 + 0xa0))(0);
      }
      if ((int *)param_1[-0x57] != (int *)0x0) {
        (**(code **)(*(int *)param_1[-0x57] + 0xa0))(0);
      }
      param_1 = param_1 + -0x67;
      (**(code **)(*param_1 + 0x4c))(_DAT_00ea1ee4,0);
      cVar1 = (**(code **)(*param_1 + 0x4c))(_DAT_00ea1ee4,piVar2);
      if (cVar1 != '\0') {
        (**(code **)(*piVar2 + 0xa0))(param_1);
      }
    }
  }
  return;
}


