// 00787d1d FUN_00787d1d [[00787d1d, 00787d47]]

int __thiscall FUN_00787d1d(int *param_1,undefined4 param_2)

{
  int iVar1;
  undefined4 unaff_retaddr;
  
  iVar1 = (**(code **)(*param_1 + 0xd4))(param_2);
  if (iVar1 == 0) {
    iVar1 = (**(code **)(*param_1 + 0xd0))(unaff_retaddr);
  }
  if (iVar1 < 0) {
    iVar1 = 0;
  }
  return iVar1;
}


