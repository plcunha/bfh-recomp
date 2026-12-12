// 007d5d08 FUN_007d5d08 [[007d5d08, 007d5d21]]

int __fastcall FUN_007d5d08(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x96;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x10))(1);
  }
  return iVar2;
}


