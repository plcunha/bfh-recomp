// 006e9c75 FUN_006e9c75 [[006e9c75, 006e9c8e]]

int __fastcall FUN_006e9c75(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x68;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


