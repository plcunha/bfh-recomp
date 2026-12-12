// 007d4a59 FUN_007d4a59 [[007d4a59, 007d4a72]]

int __fastcall FUN_007d4a59(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x2d;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x10))(1);
  }
  return iVar2;
}


