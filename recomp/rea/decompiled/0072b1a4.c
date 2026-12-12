// 0072b1a4 FUN_0072b1a4 [[0072b1a4, 0072b21e]]

bool __fastcall FUN_0072b1a4(int *param_1)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  
  cVar2 = FUN_0072aac2();
  iVar3 = (**(code **)(*param_1 + 0xe8))();
  if (iVar3 != -1) {
    if (cVar2 != '\0') {
      piVar1 = (int *)param_1[2];
      iVar3 = (**(code **)(*param_1 + 0xe8))();
      return *piVar1 < iVar3;
    }
    iVar3 = (**(code **)(*param_1 + 0xec))();
    if (iVar3 != -1) {
      iVar4 = param_1[3] - param_1[2] >> 2;
      iVar3 = (**(code **)(*param_1 + 0xec))();
      if ((param_1[3] - param_1[2] >> 2 != 0) && (*(int *)param_1[2] == 0)) {
        iVar4 = iVar4 + -1;
      }
      return iVar4 < iVar3;
    }
  }
  return false;
}


