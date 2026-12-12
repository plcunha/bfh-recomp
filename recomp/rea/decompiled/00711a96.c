// 00711a96 FUN_00711a96 [[00711a96, 00711aa9]]

int __fastcall FUN_00711a96(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0x88);
  if (*(char *)(iVar1 + 0x35) != '\0') {
    return iVar1 + 0x58;
  }
  return iVar1 + 0x48;
}


