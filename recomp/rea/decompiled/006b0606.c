// 006b0606 FUN_006b0606 [[006b0606, 006b0610]]

int __fastcall FUN_006b0606(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0xf8);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0xa8) + 0x14))(1);
  }
  return iVar2;
}


