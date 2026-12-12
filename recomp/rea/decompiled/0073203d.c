// 0073203d FUN_0073203d [[0073203d, 0073205e]]

void __fastcall FUN_0073203d(int param_1)

{
  uint uVar1;
  
  if (*(int *)(param_1 + 0x58) != 0) {
    uVar1 = 0;
    do {
      *(undefined1 *)(uVar1 + 4 + *(int *)(param_1 + 0x58)) = 0;
      uVar1 = uVar1 + 0xc0;
    } while (uVar1 < 0x300);
    *(undefined1 *)(param_1 + 0x20) = 1;
    *(undefined4 *)(param_1 + 0x28) = 0;
    *(undefined4 *)(param_1 + 0x2c) = 0;
    *(undefined4 *)(param_1 + 0x30) = 0;
    *(undefined4 *)(param_1 + 0x24) = 0;
    *(undefined4 *)(param_1 + 0x34) = 0;
    *(undefined4 *)(param_1 + 0x38) = 0;
    *(undefined4 *)(param_1 + 0x3c) = 0;
    *(undefined1 *)(param_1 + 0xc) = 1;
    return;
  }
  return;
}


