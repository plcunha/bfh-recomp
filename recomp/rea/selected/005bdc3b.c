// 005bdc3b FUN_005bdc3b [[005bdc3b, 005bdc9c]]

undefined4 __fastcall FUN_005bdc3b(int param_1)

{
  undefined1 auStack_10 [12];
  
  if (*(int *)(param_1 + 0x20) == 1) {
    FUN_0044e15a(*(undefined4 *)(param_1 + 0x24));
  }
  else {
    if (*(int *)(param_1 + 0x20) != 2) {
      return 0;
    }
    FUN_0044e15a(*(undefined4 *)(param_1 + 0x24));
  }
  *(undefined1 *)(param_1 + 0xa0) = 0;
  FUN_0044e15a(auStack_10);
  FUN_0092ae43();
  FUN_00748c26();
  return 0;
}


