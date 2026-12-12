// 007068eb FUN_007068eb [[007068eb, 00706936]]

undefined4 __fastcall FUN_007068eb(int param_1)

{
  char cVar1;
  uint uVar2;
  
  cVar1 = FUN_00727c78();
  if (cVar1 != '\0') {
    return 1;
  }
  if ((*(char *)(param_1 + 0x164) != '\0') &&
     (uVar2 = FUN_008649c7(),
     (uint)(*(int *)(*(int *)(param_1 + 0x188) + 0x24) + *(int *)(param_1 + 0x160)) < uVar2)) {
    *(undefined1 *)(param_1 + 0x70) = 0;
    *(undefined1 *)(param_1 + 0x164) = 0;
    FUN_007279e3(4);
    return 1;
  }
  return 0;
}


