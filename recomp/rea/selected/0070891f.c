// 0070891f FUN_0070891f [[0070891f, 00708938]]

int __fastcall FUN_0070891f(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0x5a;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x38))(1);
  }
  return iVar2;
}


