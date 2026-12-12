// 0079f784 FUN_0079f784 [[0079f784, 0079f79d]]

int __fastcall FUN_0079f784(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x5f;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


