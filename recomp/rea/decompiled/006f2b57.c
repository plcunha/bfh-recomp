// 006f2b57 FUN_006f2b57 [[006f2b57, 006f2b61]]

int __fastcall FUN_006f2b57(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x124);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0xa8) + 0x14))(1);
  }
  return iVar2;
}


