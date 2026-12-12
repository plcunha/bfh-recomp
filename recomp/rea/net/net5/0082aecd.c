// 0082aecd FUN_0082aecd [[0082aecd, 0082af44]]

int __thiscall FUN_0082aecd(int param_1,int param_2)

{
  int iVar1;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  if (*(char *)(param_1 + 0x105) != '\0') {
    WaitForSingleObject(*(undefined4 *)(param_1 + 0x108),0xffffffff);
  }
  iVar1 = FUN_00848467(&uStack_c,&uStack_8);
  if (iVar1 == 0) {
    FUN_0081408c(uStack_c,uStack_8);
    *(undefined4 *)(param_2 + 0x10) = 0;
    *(undefined4 *)(param_2 + 0x14) = 0;
    *(undefined4 *)(param_2 + 0x38) = 1;
  }
  if (*(char *)(param_1 + 0x105) != '\0') {
    ReleaseMutex(*(undefined4 *)(param_1 + 0x108));
  }
  return iVar1;
}


