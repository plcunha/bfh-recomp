// 007d3ce9 FUN_007d3ce9 [[007d3ce9, 007d3d02]]

int __fastcall FUN_007d3ce9(int *param_1)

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


