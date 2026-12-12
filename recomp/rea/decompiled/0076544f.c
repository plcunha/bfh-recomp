// 0076544f FUN_0076544f [[0076544f, 00765468]]

int __fastcall FUN_0076544f(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = param_1 + 0xdd;
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*param_1 + 0x14))(1);
  }
  return iVar2;
}


