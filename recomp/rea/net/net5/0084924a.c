// 0084924a FUN_0084924a [[0084924a, 0084928f]]

bool __fastcall FUN_0084924a(int param_1,byte param_2,uint param_3)

{
  bool bVar1;
  
  FUN_00813f05(&param_3,4);
  param_3 = (uint)param_2;
  FUN_00813f05(&param_3,8);
  bVar1 = *(char *)(param_1 + 0x20) == '\0';
  if (!bVar1) {
    *(undefined4 *)(param_1 + 0x24) = 0;
    *(undefined1 *)(param_1 + 0x20) = 0;
  }
  return bVar1;
}


