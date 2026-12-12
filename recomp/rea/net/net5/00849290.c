// 00849290 FUN_00849290 [[00849290, 008492e8]]

bool __fastcall FUN_00849290(int param_1,uint param_2,uint param_3,undefined4 param_4)

{
  bool bVar1;
  uint uStack_8;
  
  uStack_8 = param_2 & 0x3f;
  FUN_00813f05(&uStack_8,6);
  param_3 = param_3 & 0x3f;
  FUN_00813f05(&param_3,6);
  param_3 = param_4;
  FUN_00813f05(&param_3,0x20);
  bVar1 = *(char *)(param_1 + 0x20) == '\0';
  if (!bVar1) {
    *(undefined4 *)(param_1 + 0x24) = 0;
    *(undefined1 *)(param_1 + 0x20) = 0;
  }
  return bVar1;
}


