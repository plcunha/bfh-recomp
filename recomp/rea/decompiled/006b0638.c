// 006b0638 FUN_006b0638 [[006b0638, 006b063f]]

undefined4 __fastcall FUN_006b0638(int param_1)

{
  if (*(int *)(param_1 + 0x10) != 0) {
    return *(undefined4 *)(*(int *)(param_1 + 0x10) + 4);
  }
  return 0;
}


