// 006f2af0 FUN_006f2af0 [[006f2af0, 006f2b09]]

int __fastcall FUN_006f2af0(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x73;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


