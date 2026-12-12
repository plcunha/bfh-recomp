// 00765498 FUN_00765498 [[00765498, 0076549f]]

int __fastcall FUN_00765498(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x36c);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -8) + 0x14))(1);
  }
  return iVar2;
}


