// 00789132 FUN_00789132 [[007883c1, 007883f8] [00789132, 00789140]]

int FUN_00789132(undefined4 param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  FUN_007887e5();
  iVar1 = FUN_00787dc1(param_1);
  iVar3 = 0;
  if ((iVar1 != 0) && (0 < *(int *)(iVar1 + 0x10))) {
    do {
      iVar2 = FUN_00787e22(iVar3);
      if (iVar2 == param_2) {
        return iVar3;
      }
      iVar3 = iVar3 + 1;
    } while (iVar3 < *(int *)(iVar1 + 0x10));
  }
  return -1;
}


