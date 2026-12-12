// 006f9aa3 FUN_006f9aa3 [[006f9aa3, 006f9aad]]

int __fastcall FUN_006f9aa3(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x60);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x248) + 0x14))(1);
  }
  return iVar2;
}


