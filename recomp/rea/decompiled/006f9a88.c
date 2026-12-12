// 006f9a88 FUN_006f9a88 [[006f9a88, 006f9a8f]]

int __fastcall FUN_006f9a88(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x234);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x74) + 0x14))(1);
  }
  return iVar2;
}


