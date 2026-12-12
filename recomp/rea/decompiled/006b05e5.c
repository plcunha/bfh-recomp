// 006b05e5 FUN_006b05e5 [[006b05e5, 006b05ef]]

int __fastcall FUN_006b05e5(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 8);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x198) + 0x14))(1);
  }
  return iVar2;
}


