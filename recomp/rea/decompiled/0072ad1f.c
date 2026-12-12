// 0072ad1f FUN_0072ad1f [[0072ad1f, 0072ad50]]

char __fastcall FUN_0072ad1f(int param_1)

{
  uint uVar1;
  char cVar2;
  
  cVar2 = *(char *)(param_1 + 0x47);
  *(undefined1 *)(param_1 + 0x47) = 0;
  if ((cVar2 != '\0') && (*(int *)(param_1 + 0x18) != 0)) {
    uVar1 = FUN_008649c7();
    if (uVar1 < *(uint *)(param_1 + 0x18)) {
      *(undefined1 *)(param_1 + 0x47) = 1;
      cVar2 = '\0';
    }
    else {
      *(undefined4 *)(param_1 + 0x18) = 0;
    }
  }
  return cVar2;
}


