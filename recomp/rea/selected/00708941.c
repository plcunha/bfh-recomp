// 00708941 FUN_00708941 [[00708941, 00708948]]

int __fastcall FUN_00708941(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x158);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x10) + 0x38))(1);
  }
  return iVar2;
}


