// 0065b259 FUN_0065b259 [[0065b259, 0065b272]]

int __fastcall FUN_0065b259(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x2b;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


