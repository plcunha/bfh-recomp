// 0074e3eb FUN_0074e3eb [[0074e3eb, 0074e3f5]]

int __fastcall FUN_0074e3eb(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 4);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -600) + 0x14))(1);
  }
  return iVar2;
}


