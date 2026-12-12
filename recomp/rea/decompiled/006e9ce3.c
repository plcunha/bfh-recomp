// 006e9ce3 FUN_006e9ce3 [[006e9ce3, 006e9ced]]

int __fastcall FUN_006e9ce3(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0xc);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x194) + 0x14))(1);
  }
  return iVar2;
}


