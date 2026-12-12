// 008483da FUN_008483da [[008483da, 0084845e]]

undefined4 __thiscall
FUN_008483da(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  char cVar1;
  
  cVar1 = FUN_0084924a(8);
  if ((cVar1 != '\0') &&
     (cVar1 = FUN_00849290(*(undefined4 *)(param_1 + 0x4c),*(undefined4 *)(param_1 + 0xe8)),
     cVar1 != '\0')) {
    FUN_0058ed1d(*(int *)(param_1 + 0x54) != -1);
    param_3 = param_4;
    FUN_00813f05(&param_3,0x20);
    param_3 = param_5;
    FUN_00813f05(&param_3,0x20);
    if (*(char *)(param_2 + 0x20) == '\0') {
      return 0;
    }
    *(undefined4 *)(param_2 + 0x24) = 0;
    *(undefined1 *)(param_2 + 0x20) = 0;
  }
  return 9;
}


