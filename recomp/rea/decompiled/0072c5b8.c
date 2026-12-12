// 0072c5b8 FUN_0072c5b8 [[0072c5b8, 0072c5dd]]

void __fastcall FUN_0072c5b8(int param_1)

{
  undefined4 uVar1;
  
  if (*(char *)(param_1 + 0x49) != '\0') {
    if (*(int *)(param_1 + 0x40) == 2) {
      uVar1 = FUN_008649c7();
      FUN_0072c0f7(uVar1);
      return;
    }
    *(undefined4 *)(param_1 + 0x40) = 2;
  }
  return;
}


