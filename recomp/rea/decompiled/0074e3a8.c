// 0074e3a8 FUN_0074e3a8 [[0074e3a8, 0074e3c1]]

int __fastcall FUN_0074e3a8(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x97;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


